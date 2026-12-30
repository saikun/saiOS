#include "intc.h"
#include "platform.h"

// PL190 VIC: 32 interrupts in one register.
// Its hardware vectoring feature is not used.

#define VIC_IRQSTATUS REG(INTC_BASE + 0x00)
#define VIC_INTSELECT REG(INTC_BASE + 0x0C)
#define VIC_ENABLE    REG(INTC_BASE + 0x10)
#define VIC_ENCLEAR   REG(INTC_BASE + 0x14)

void intc_init() {
    VIC_ENCLEAR = 0xFFFFFFFF;
    VIC_INTSELECT = 0;          // Deliver everything as IRQ, not FIQ
}

void intc_enable(unsigned int irq) {
    // Writing 0 bits has no effect, so no read-modify-write is needed
    VIC_ENABLE = 1u << irq;
}

int intc_pending() {
    unsigned int status = VIC_IRQSTATUS;
    int i;

    for (i = 0; i < 32; i++) {
        if (status & (1u << i)) return i;
    }
    return INTC_NONE;
}
