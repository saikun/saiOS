#include "intc.h"
#include "platform.h"

// BCM2837: 64 GPU interrupts, split into two 32-bit registers

#define PENDING_1     REG(INTC_BASE + 0x04)
#define PENDING_2     REG(INTC_BASE + 0x08)
#define ENABLE_1      REG(INTC_BASE + 0x10)
#define ENABLE_2      REG(INTC_BASE + 0x14)
#define DISABLE_1     REG(INTC_BASE + 0x1C)
#define DISABLE_2     REG(INTC_BASE + 0x20)
#define DISABLE_BASIC REG(INTC_BASE + 0x24)

void intc_init() {
    DISABLE_1 = 0xFFFFFFFF;
    DISABLE_2 = 0xFFFFFFFF;
    DISABLE_BASIC = 0xFF;
}

void intc_enable(unsigned int irq) {
    // Writing 0 bits has no effect, so no read-modify-write is needed
    if (irq < 32) {
        ENABLE_1 = 1u << irq;
    } else {
        ENABLE_2 = 1u << (irq - 32);
    }
}

int intc_pending() {
    unsigned int p1 = PENDING_1;
    unsigned int p2 = PENDING_2;
    int i;

    for (i = 0; i < 32; i++) {
        if (p1 & (1u << i)) return i;
        if (p2 & (1u << i)) return i + 32;
    }
    return INTC_NONE;
}
