#include "lock.h"
#include "irq.h"
#include "task.h"

void lock_acquire(struct lock *l) {
    while (1) {
        // "Is it free? Then take it" has the same problem as counter++: two
        // tasks could both see 0. Masking IRQs prevents a switch in between.
        // This is enough because only one CPU core is running.
        unsigned int state = irq_save();
        int taken = !l->held;

        if (taken) l->held = 1;
        irq_restore(state);

        if (taken) return;
        task_yield();           // Let the task that holds the lock continue
    }
}

void lock_release(struct lock *l) {
    l->held = 0;                // A single write cannot be split
}
