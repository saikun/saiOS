#ifndef TIMER_H
#define TIMER_H

// Periodic timer interface. Each machine has its own implementation:
//   timer_bcm2837.c (Raspberry Pi 3), timer_sp804.c (QEMU VersatilePB)
// build.bat links only the one for the target.

#define TIMER_HZ 100     // Interrupts per second, as set up by main

void timer_init(unsigned int interval_us);  // Start periodic interrupts
unsigned int timer_ticks();                 // Interrupts since timer_init

#endif
