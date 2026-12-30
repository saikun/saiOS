#include "uart.h"
#include "irq.h"
#include "platform.h"

// PL011 UART. Both machines have the same one, at different addresses.

#define UART_DR   REG(UART_BASE + 0x00)
#define UART_FR   REG(UART_BASE + 0x18)
#define UART_LCRH REG(UART_BASE + 0x2C)
#define UART_CR   REG(UART_BASE + 0x30)
#define UART_IMSC REG(UART_BASE + 0x38)
#define UART_ICR  REG(UART_BASE + 0x44)

// RX: the FIFO reached its threshold.
// RT: receive timeout, fewer characters than that are waiting (e.g. one key).
#define UART_INT_RX (1 << 4)
#define UART_INT_RT (1 << 6)

// Ring buffer: the interrupt handler only moves rx_head, and
// uart_try_getc only moves rx_tail, so no lock is needed.
#define RX_SIZE 128             // Must be a power of two
static volatile char rx_buf[RX_SIZE];
static volatile unsigned int rx_head;
static volatile unsigned int rx_tail;

static void uart_irq_handler() {
    // Acknowledge first, so a character arriving later raises a new interrupt
    UART_ICR = UART_INT_RX | UART_INT_RT;

    // FR bit 4 is RXFE: Receive FIFO Empty
    while (!(UART_FR & (1 << 4))) {
        char c = (char)(UART_DR & 0xFF);
        unsigned int next = (rx_head + 1) & (RX_SIZE - 1);

        if (next != rx_tail) {  // Drop the character if the buffer is full
            rx_buf[rx_head] = c;
            rx_head = next;     // Publish only after the data is stored
        }
    }
}

void uart_init() {
#ifndef TARGET_RPI3
    // No firmware has set up the UART on QEMU: 8 bits, FIFO on, enable TX/RX.
    // (For Raspberry Pi, GPU firmware configures this, including baud rate)
    UART_LCRH = (3 << 5) | (1 << 4);
    UART_CR = (1 << 9) | (1 << 8) | (1 << 0);
#endif

    irq_register(UART_IRQ, uart_irq_handler);
    UART_IMSC = UART_INT_RX | UART_INT_RT;
}

void uart_putc(char c) {
    // Wait until there is room (FR bit 5 is TXFF: Transmit FIFO Full).
    // The check and the write must not be separated by a task switch: another
    // task could fill the last place, and our character would be lost.
    while (1) {
        unsigned int state = irq_save();
        int room = !(UART_FR & (1 << 5));

        if (room) UART_DR = (unsigned int)c;
        irq_restore(state);     // Interrupts can run between attempts
        if (room) return;
    }
}

int uart_try_getc(char *c) {
    if (rx_tail == rx_head) return 0;

    *c = rx_buf[rx_tail];
    rx_tail = (rx_tail + 1) & (RX_SIZE - 1);
    return 1;
}
