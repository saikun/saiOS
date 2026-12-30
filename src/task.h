#ifndef TASK_H
#define TASK_H

// A task runs until it calls task_yield() or finishes (cooperative). In
// preemptive mode, the timer interrupt also switches tasks by force.
// The code that is already running at boot (main, then the shell) is task 0.

// Returns 1, or 0 if there is no free slot. The new task first runs when
// another task yields. It ends when entry returns.
int task_create(void (*entry)(void *arg), void *arg);

void task_yield();  // Let the other tasks run, then come back here

void task_set_preemptive(int on);   // Off at startup

// Timer ticks that the calling task itself has used, not counting other tasks
unsigned int task_cpu_ticks();

// Called on every timer interrupt. Returns 1 if the time slice is used up.
int task_tick();

#endif
