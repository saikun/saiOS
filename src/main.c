#include "uart.h"
#include "console.h"
#include "irq.h"
#include "timer.h"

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
    unsigned int counter = 0;   // Last tick count printed

    irq_init();
    uart_init(); // Initialize UART and its receive interrupt

    // 0x1a = HYP, 0x13 = SVC
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    uart_puts("\nCPU mode at boot: ");
    print_hex(boot_mode);
    uart_puts(", now: ");
    print_hex(cpsr & 0x1F);
    uart_puts("\n");

    timer_init(1000000);        // One interrupt per second
    irq_enable_cpu();

    while(1) {
        unsigned int now = timer_ticks();

        // The timer interrupt only counts. Printing is slow, so it is done here
        if (now != counter) {
            counter = now;
            uart_puts("Hello saiOS! Counter: ");
            print_dec(counter);
            uart_puts("\n");
        }

        // No need to wait for the next second: this loop is never blocked
        show_input();
    }
}
