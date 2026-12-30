#ifndef DEMO_H
#define DEMO_H

enum demo_mode {
    DEMO_COOP,          // A and B both yield after each letter
    DEMO_HOG,           // B never yields
    DEMO_PREEMPT,       // Nobody yields. The timer switches tasks
    DEMO_RACE,          // Both add to one counter, without protection
    DEMO_LOCK           // The same, but protected by a lock
};

// Start tasks A and B, which run while the shell keeps running.
// Returns 1, or 0 if the previous demo has not finished yet.
int demo_start(enum demo_mode mode);

#endif
