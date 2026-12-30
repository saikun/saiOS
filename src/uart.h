#ifndef UART_H
#define UART_H

// Hardware addresses should not be here! Expose only the interfaces
void uart_init();
void uart_putc(char c);
int uart_try_getc(char *c);  // Returns 1 and sets *c, or 0 if no input

#endif
