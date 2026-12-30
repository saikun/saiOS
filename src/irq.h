#ifndef IRQ_H
#define IRQ_H

typedef void (*irq_handler_t)();

void irq_init();
void irq_register(unsigned int irq, irq_handler_t handler);
void irq_enable_cpu();  // Clear the CPU's IRQ mask bit

#endif
