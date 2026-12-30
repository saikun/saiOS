#ifndef PLATFORM_H
#define PLATFORM_H

// Addresses and interrupt numbers that differ between machines

#ifdef TARGET_RPI3
#define UART_BASE 0x3F201000
#define UART_IRQ  57            // GPU interrupt 57
#define INTC_BASE 0x3F00B200    // BCM2837 interrupt controller
#else
#define UART_BASE 0x101f1000
#define UART_IRQ  12            // VIC line 12
#define INTC_BASE 0x10140000    // PL190 VIC
#endif

#define REG(addr) (*(volatile unsigned int *)(addr))

#endif
