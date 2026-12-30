#ifndef INTC_H
#define INTC_H

// Interrupt controller interface. Each machine has its own implementation:
//   intc_bcm2837.c (Raspberry Pi 3), intc_pl190.c (QEMU VersatilePB)
// build.bat links only the one for the target.

#define INTC_NONE (-1)

void intc_init();                    // Disable every interrupt source
void intc_enable(unsigned int irq);  // Let one source reach the CPU
int intc_pending();                  // Pending IRQ number, or INTC_NONE

#endif
