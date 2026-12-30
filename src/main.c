#include "uart.h"
#include "console.h"
#include "fs.h"
#include "irq.h"
#include "mmu.h"
#include "page.h"
#include "timer.h"
#include "shell.h"

void main(unsigned int boot_mode) {
    unsigned int cpsr;

    page_init();
    mmu_init();
    fs_init();
    irq_init();
    uart_init(); // Initialize UART and its receive interrupt

    // 0x1a = HYP, 0x13 = SVC
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    uart_puts("\nCPU mode at boot: ");
    print_hex(boot_mode);
    uart_puts(", now: ");
    print_hex(cpsr & 0x1F);
    uart_puts("\n");

    timer_init(1000000 / TIMER_HZ);
    irq_enable_cpu();

    uart_puts("Welcome to saiOS! Type help for commands.\n");
    shell_run();
}
