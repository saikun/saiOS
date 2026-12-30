#include "console.h"
#include "uart.h"

// Helper function to print a string
void uart_puts(const char *str) {
    while (*str) {
        if (*str == '\n') {
            uart_putc('\r'); // Add carriage return to prevent formatting issues
        }
        uart_putc(*str++);
    }
}

// Helper function to print a decimal number
void print_dec(unsigned int val) {
    char buf[12];
    int i = 0;
    
    if (val == 0) {
        uart_putc('0');
        return;
    }
    
    // Convert to string (reverse order)
    while (val > 0) {
        buf[i++] = (val % 10) + '0';
        val /= 10;
    }
    
    // Print in correct order
    while (i > 0) {
        uart_putc(buf[--i]);
    }
}

// Helper function to print a hexadecimal number
void print_hex(unsigned int val) {
    int shift;

    uart_puts("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        uart_putc("0123456789abcdef"[(val >> shift) & 0xF]);
    }
}
