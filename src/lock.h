#ifndef LOCK_H
#define LOCK_H

// A lock lets one task at a time into a section of code. Other tasks that want
// the same lock wait. Interrupts and unrelated tasks keep running, unlike with
// irq_save. Never use a lock in an interrupt handler: it cannot wait.

struct lock {
    volatile int held;          // 0 = free. Start with 0
};

void lock_acquire(struct lock *l);  // Wait until free, then take it
void lock_release(struct lock *l);

#endif
