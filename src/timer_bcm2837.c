#include "timer.h"
#include "irq.h"
#include "platform.h"

// BCM2837 System Timer: a counter that always counts up at 1 MHz. It raises
// an interrupt when the counter equals a compare register.
// Channels 0 and 2 are used by the GPU, so we use channel 1.

#define TIMER_CS  REG(TIMER_BASE + 0x00)    // Match flags
#define TIMER_CLO REG(TIMER_BASE + 0x04)    // Counter, lower 32 bits
#define TIMER_C1  REG(TIMER_BASE + 0x10)    // Compare value, channel 1

#define CS_M1 (1 << 1)

static unsigned int interval;

// volatile: changed by the interrupt handler, read by normal code
static volatile unsigned int ticks;

static void timer_irq_handler() {
    // The interrupt only fires when the counter is exactly equal to C1. If we
    // are so late that the new target has already passed, it would not fire
    // until the counter wraps around (71 minutes), so go on to the next one.
    do {
        TIMER_CS = CS_M1;       // Writing 1 clears the match flag

        // Add to the previous target, not to the current time, so that the
        // interrupt handling delay does not accumulate. Overflow is harmless.
        TIMER_C1 += interval;
        ticks++;
    } while ((int)(TIMER_CLO - TIMER_C1) >= 0);
}

void timer_init(unsigned int interval_us) {
    interval = interval_us;     // 1 count = 1 us
    TIMER_C1 = TIMER_CLO + interval;
    TIMER_CS = CS_M1;           // Forget any earlier match

    irq_register(TIMER_IRQ, timer_irq_handler);
}

unsigned int timer_ticks() {
    return ticks;
}
