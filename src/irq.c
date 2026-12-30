#include "irq.h"
#include "intc.h"
#include "console.h"
#include "platform.h"
#include "task.h"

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

unsigned int irq_save() {
    unsigned int cpsr;
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    __asm__ volatile("msr cpsr_c, %0" : : "r"(cpsr | (1u << 7)) : "memory");
    return cpsr;
}

void irq_restore(unsigned int state) {
    __asm__ volatile("msr cpsr_c, %0" : : "r"(state) : "memory");
}

// Called from irq_entry in vectors.s, with IRQs masked.
// Returns 1 if the interrupted task must give up the CPU now.
int irq_dispatch() {
    int irq = intc_pending();
    if (irq != INTC_NONE && handlers[irq]) {
        handlers[irq]();
        if (irq == TIMER_IRQ) return task_tick();
    }
    return 0;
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

    if (type == 4) {            // Data abort: the CPU recorded the details
        unsigned int fault_addr, status;

        __asm__ volatile("mrc p15, 0, %0, c6, c0, 0" : "=r"(fault_addr));
        __asm__ volatile("mrc p15, 0, %0, c5, c0, 0" : "=r"(status));
        status &= 0xF;
        uart_puts("Accessed address: ");
        print_hex(fault_addr);
        uart_puts(", status: ");
        print_hex(status);
        // 5: empty L1 entry, 7: empty L2 entry
        if (status == 5 || status == 7) uart_puts(" (not mapped)");
        uart_puts("\n");
    }
    while (1);
}
