#include "irq.h"
#include "intc.h"
#include "console.h"

// Machine-independent interrupt handling. Hardware is reached via intc.h.

#define IRQ_MAX 64

static irq_handler_t handlers[IRQ_MAX];

void irq_init() {
    intc_init();
}

void irq_register(unsigned int irq, irq_handler_t handler) {
    if (irq >= IRQ_MAX) return;
    handlers[irq] = handler;    // Must be set before the source is enabled
    intc_enable(irq);
}

void irq_enable_cpu() {
    unsigned int cpsr;
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    cpsr &= ~(1u << 7);         // I bit: 1 = IRQ masked
    __asm__ volatile("msr cpsr_c, %0" : : "r"(cpsr) : "memory");
}

// Called from irq_entry in vectors.s, with IRQs masked
void irq_dispatch() {
    int irq = intc_pending();
    if (irq != INTC_NONE && handlers[irq]) {
        handlers[irq]();
    }
}

// Called from vectors.s for exceptions we do not handle. Does not return.
void exception_fatal(unsigned int type, unsigned int addr) {
    static const char *const names[] = {
        "Unexpected vector", "Undefined instruction", "SVC", "Prefetch abort",
        "Data abort", "Unused", "IRQ", "FIQ"
    };
    uart_puts("\n*** Exception: ");
    uart_puts(names[type]);
    uart_puts(" at ");
    print_hex(addr);
    uart_puts("\n");
    while (1);
}
