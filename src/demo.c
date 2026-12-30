#include "demo.h"
#include "console.h"
#include "irq.h"
#include "lock.h"
#include "task.h"
#include "uart.h"

// Makes task switching visible. Two kinds of demo, each with two tasks:
//   letters: both do the same work and print a letter for each step
//   counter: both add 1 to the same variable, many times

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

// Called by each task at its end. Returns 1 for the last one.
static int finish() {
    // "running--" reads, subtracts and writes. If the other task ran between
    // those steps, one of the updates would be lost.
    unsigned int state = irq_save();
    int last;

    running--;
    last = (running == 0);
    if (last) task_set_preemptive(0);
    irq_restore(state);
    return last;
}

static void letter_main(void *arg) {
    struct letter_task *self = arg;
    int i;

    for (i = 0; i < LETTERS; i++) {
        uart_putc(self->letter);
        work();
        if (self->yields) task_yield();
    }

    if (finish()) uart_puts("\nDemo finished. Press Enter for a prompt.\n");
}

#define COUNT_TICKS 100                 // 1 second of CPU time per task

struct count_task {
    unsigned int added;                 // Only its own task writes this
};

static struct count_task count_a, count_b;
static volatile unsigned int counter;   // Both tasks write this
static struct lock counter_lock;
static int use_lock;

// counter++, with its three steps written out. A switch between the read and
// the write makes the other task's additions disappear: value is then old.
// The delay makes that likely. It is also needed to see the problem on QEMU,
// which does not interrupt a short run of instructions without a branch.
static void slow_increment() {
    unsigned int value = counter;       // Read
    volatile int delay;

    for (delay = 0; delay < 20; delay++);
    value = value + 1;                  // Add
    counter = value;                    // Write
}

static void count_main(void *arg) {
    struct count_task *self = arg;

    while (task_cpu_ticks() < COUNT_TICKS) {
        if (use_lock) lock_acquire(&counter_lock);
        slow_increment();
        if (use_lock) lock_release(&counter_lock);
        self->added++;
    }

    if (finish()) {
        unsigned int expected = count_a.added + count_b.added;

        uart_puts("\nA added:  ");
        print_dec(count_a.added);
        uart_puts("\nB added:  ");
        print_dec(count_b.added);
        uart_puts("\nExpected: ");
        print_dec(expected);
        uart_puts("\nCounter:  ");
        print_dec(counter);
        uart_puts("\nLost:     ");
        print_dec(expected - counter);
        uart_puts("\nDemo finished. Press Enter for a prompt.\n");
    }
}

int demo_start(enum demo_mode mode) {
    if (running > 0) return 0;

    task_a.yields = (mode != DEMO_PREEMPT);
    task_b.yields = (mode == DEMO_COOP);
    if (mode == DEMO_RACE || mode == DEMO_LOCK) {
        counter = 0;
        count_a.added = 0;
        count_b.added = 0;
        use_lock = (mode == DEMO_LOCK);
        if (task_create(count_main, &count_a)) running++;
        if (task_create(count_main, &count_b)) running++;
    } else {
        if (task_create(letter_main, &task_a)) running++;
        if (task_create(letter_main, &task_b)) running++;
    }

    if (running > 0 && mode != DEMO_COOP && mode != DEMO_HOG) {
        task_set_preemptive(1);
    }
    return 1;
}
