#include "timer.h"
#include "irq.h"
#include "platform.h"

// SP804: counts down at 1 MHz. In periodic mode it raises an interrupt at
// zero, then reloads the start value and continues by itself.

#define TIMER_LOAD   REG(TIMER_BASE + 0x00)
#define TIMER_CTRL   REG(TIMER_BASE + 0x08)
#define TIMER_INTCLR REG(TIMER_BASE + 0x0C)

#define CTRL_ENABLE     (1 << 7)
#define CTRL_PERIODIC   (1 << 6)
#define CTRL_INT_ENABLE (1 << 5)
#define CTRL_32BIT      (1 << 1)

// volatile: changed by the interrupt handler, read by normal code
static volatile unsigned int ticks;

static void timer_irq_handler() {
    TIMER_INTCLR = 1;           // Any value clears the interrupt
    ticks++;
}

void timer_init(unsigned int interval_us) {
    TIMER_CTRL = 0;             // Stop while changing the settings
    TIMER_LOAD = interval_us;   // 1 count = 1 us
    TIMER_INTCLR = 1;

    irq_register(TIMER_IRQ, timer_irq_handler);
    TIMER_CTRL = CTRL_ENABLE | CTRL_PERIODIC | CTRL_INT_ENABLE | CTRL_32BIT;
}

unsigned int timer_ticks() {
    return ticks;
}
