#include "uart.h"
#include "console.h"
#include "irq.h"

// Simple delay function
void delay(volatile unsigned int count) {
    while(count--) {
        __asm__ volatile("nop");
    }
}

// Print everything typed since the last call
static void show_input() {
    char c;

    if (!uart_try_getc(&c)) return;

    uart_puts("Received: ");
    do {
        uart_putc(c);
    } while (uart_try_getc(&c));
    uart_puts("\n");
}

void main(unsigned int boot_mode) {
    unsigned int cpsr;
    unsigned int counter = 0;

    irq_init();
    uart_init(); // Initialize UART and its receive interrupt

    // 0x1a = HYP, 0x13 = SVC
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    uart_puts("\nCPU mode at boot: ");
    print_hex(boot_mode);
    uart_puts(", now: ");
    print_hex(cpsr & 0x1F);
    uart_puts("\n");

    irq_enable_cpu();

    while(1) {
        // Print fixed string + incrementing counter
        uart_puts("Hello saiOS! Counter: ");
        print_dec(counter);
        uart_puts("\n");
        
        counter++;
        
        // The CPU is busy here, but typed characters are still received
        // because the UART interrupts this loop
        delay(5000000);

        show_input();
    }
}
