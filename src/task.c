#include "task.h"
#include "irq.h"

#define TASK_MAX    4
#define STACK_WORDS 1024        // 4 KB per task
#define SLICE_TICKS 10          // 100 ms, for preemptive mode

struct task {
    int used;
    unsigned int sp;            // Saved stack pointer while not running
    void (*entry)(void *arg);
    void *arg;
    volatile unsigned int cpu_ticks;
};

// Task 0 is already running, on the stack that boot.s set up. Its sp is
// filled in the first time it is switched out.
static struct task tasks[TASK_MAX] = { { 1 } };
static int current;
static volatile int preemptive;
static int slice_used;          // Ticks since the last switch

// One stack per task (slot 0 is unused). Stacks must be 8-byte aligned.
static unsigned int stacks[TASK_MAX][STACK_WORDS] __attribute__((aligned(8)));

// In switch.s
void context_switch(unsigned int *old_sp, unsigned int new_sp);

// Every new task starts here
static void task_start() {
    irq_enable_cpu();           // task_yield switched to us with IRQs masked
    tasks[current].entry(tasks[current].arg);

    // Finished. Nobody switches back to an unused slot, so this never returns.
    tasks[current].used = 0;
    task_yield();
}

int task_create(void (*entry)(void *arg), void *arg) {
    int i, r;

    for (i = 1; i < TASK_MAX; i++) {
        if (!tasks[i].used) {
            unsigned int *sp = &stacks[i][STACK_WORDS]; // Stacks grow down

            // Build the same stack contents that context_switch leaves, as if
            // the task had been switched out just before task_start.
            *--sp = (unsigned int)task_start;           // lr: where to go
            for (r = 0; r < 8; r++) *--sp = 0;          // r4-r11

            tasks[i].sp = (unsigned int)sp;
            tasks[i].entry = entry;
            tasks[i].arg = arg;
            tasks[i].cpu_ticks = 0;
            tasks[i].used = 1;
            return 1;
        }
    }
    return 0;
}

void task_yield() {
    // A timer interrupt in the middle of a switch would start another switch
    unsigned int state = irq_save();
    int prev = current;
    int next = current;

    // Round robin: take the next used slot after the current one
    do {
        next = (next + 1) % TASK_MAX;
    } while (!tasks[next].used && next != prev);

    slice_used = 0;
    if (next != prev) {
        current = next;
        context_switch(&tasks[prev].sp, tasks[next].sp);
        // Execution continues here when another task switches back to prev
    }
    irq_restore(state);         // state is on this task's own stack
}

void task_set_preemptive(int on) {
    preemptive = on;
}

unsigned int task_cpu_ticks() {
    return tasks[current].cpu_ticks;
}

int task_tick() {
    tasks[current].cpu_ticks++;
    slice_used++;
    return preemptive && slice_used >= SLICE_TICKS;
}
