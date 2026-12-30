#ifndef PLATFORM_H
#define PLATFORM_H

// Addresses and interrupt numbers that differ between machines

#ifdef TARGET_RPI3
#define UART_BASE 0x3F201000
#define UART_IRQ  57            // GPU interrupt 57
#define INTC_BASE 0x3F00B200    // BCM2837 interrupt controller
#define TIMER_BASE 0x3F003000   // BCM2837 System Timer
#define TIMER_IRQ 1             // GPU interrupt 1: channel 1
#define DEVICE_START 0x3F000000 // Mapped by mmu.c, in units of 1 MB
#define DEVICE_END   0x40000000
#else
#define UART_BASE 0x101f1000
#define UART_IRQ  12            // VIC line 12
#define INTC_BASE 0x10140000    // PL190 VIC
#define TIMER_BASE 0x101E2000   // SP804
#define TIMER_IRQ 4             // VIC line 4
#define DEVICE_START 0x10000000 // Mapped by mmu.c, in units of 1 MB
#define DEVICE_END   0x10200000
#endif

// RAM that we use. Both machines have more, but this is plenty for now.
// The first 1 MB holds the stacks and the kernel (checked by linker/*.ld).
#define PAGE_POOL_START 0x00100000
#define PAGE_POOL_END   0x01000000
#define RAM_END         PAGE_POOL_END

#define REG(addr) (*(volatile unsigned int *)(addr))

#endif
