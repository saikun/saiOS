#ifndef IRQ_H
#define IRQ_H

typedef void (*irq_handler_t)();

void irq_init();
void irq_register(unsigned int irq, irq_handler_t handler);
void irq_enable_cpu();  // Clear the CPU's IRQ mask bit

// Protect a short section that must not be interrupted. irq_restore goes back
// to the state before irq_save, so sections may be nested.
unsigned int irq_save();
void irq_restore(unsigned int state);

#endif
