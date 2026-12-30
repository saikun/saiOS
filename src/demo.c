#include "demo.h"
#include "console.h"
#include "irq.h"
#include "task.h"
#include "uart.h"

// Makes task switching visible: two tasks do the same work and print a letter
// for each step.

#define LETTERS    100                  // Per task
#define WORK_TICKS 3                    // 30 ms of CPU time per letter

struct letter_task {
    char letter;
    int yields;
};

static struct letter_task task_a = { 'A', 1 };
static struct letter_task task_b = { 'B', 1 };
static int running;                     // Demo tasks that have not finished

// Pretend to compute. Only the time this task really runs is counted, so the
// amount of work is the same in every mode.
static void work() {
    unsigned int start = task_cpu_ticks();

    while (task_cpu_ticks() - start < WORK_TICKS);
}

static void letter_main(void *arg) {
    struct letter_task *self = arg;
    unsigned int state;
    int i, last;

    for (i = 0; i < LETTERS; i++) {
        uart_putc(self->letter);
        work();
        if (self->yields) task_yield();
    }

    // "running--" reads, subtracts and writes. If the other task ran between
    // those steps, one of the updates would be lost.
    state = irq_save();
    running--;
    last = (running == 0);
    if (last) task_set_preemptive(0);
    irq_restore(state);

    if (last) uart_puts("\nDemo finished. Press Enter for a prompt.\n");
}

int demo_start(enum demo_mode mode) {
    if (running > 0) return 0;

    task_a.yields = (mode != DEMO_PREEMPT);
    task_b.yields = (mode == DEMO_COOP);
    if (task_create(letter_main, &task_a)) running++;
    if (task_create(letter_main, &task_b)) running++;
    if (running > 0 && mode == DEMO_PREEMPT) task_set_preemptive(1);
    return 1;
}
