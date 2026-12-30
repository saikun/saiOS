#include "shell.h"
#include "console.h"
#include "demo.h"
#include "memdemo.h"
#include "task.h"
#include "timer.h"
#include "uart.h"

// A minimal shell: read one line, split it into words, run the command.

#define LINE_SIZE 64            // Including the terminating '\0'
#define ARGS_MAX  8

struct command {
    const char *name;
    const char *help;
    void (*run)(int argc, char **argv);     // argv[0] is the command name
};

static void cmd_help(int argc, char **argv);
static void cmd_demo(int argc, char **argv);

static void cmd_echo(int argc, char **argv) {
    int i;

    for (i = 1; i < argc; i++) {
        if (i > 1) uart_putc(' ');
        uart_puts(argv[i]);
    }
    uart_puts("\n");
}

static void cmd_uptime(int argc, char **argv) {
    print_dec(timer_ticks() / TIMER_HZ);
    uart_puts(" seconds\n");
}

static void cmd_clear(int argc, char **argv) {
    uart_puts("\x1b[2J\x1b[H"); // Terminal codes: erase screen, cursor to top
}

static void cmd_mem(int argc, char **argv) {
    memdemo_pages();
}

static void cmd_mmu(int argc, char **argv) {
    memdemo_map();
}

static void cmd_fault(int argc, char **argv) {
    memdemo_fault();
}

// To add a command, write a function and add one line here
static const struct command commands[] = {
    { "help",   "Show this list",             cmd_help },
    { "echo",   "Print the arguments",        cmd_echo },
    { "uptime", "Show seconds since startup", cmd_uptime },
    { "clear",  "Clear the screen",           cmd_clear },
    { "demo",   "Run two tasks. Type demo for the list", cmd_demo },
    { "mem",    "Allocate and free 4 KB pages", cmd_mem },
    { "mmu",    "Map one address to two pages in turn", cmd_mmu },
    { "fault",  "Read an unmapped address (stops saiOS)", cmd_fault },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(int argc, char **argv) {
    unsigned int i;

    for (i = 0; i < COMMAND_COUNT; i++) {
        uart_puts(commands[i].name);
        uart_puts(": ");
        uart_puts(commands[i].help);
        uart_puts("\n");
    }
}

static int str_equal(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;            // Equal only if both strings ended
}

static void cmd_demo(int argc, char **argv) {
    static const struct {
        const char *name;
        const char *help;
        enum demo_mode mode;
    } demos[] = {
        { "coop",    "A and B both yield after each letter",       DEMO_COOP },
        { "hog",     "B never yields",                             DEMO_HOG },
        { "preempt", "Nobody yields, the timer switches tasks",    DEMO_PREEMPT },
        { "race",    "A and B add to one counter, no protection",  DEMO_RACE },
        { "lock",    "The same as race, but with a lock",          DEMO_LOCK },
    };
    unsigned int i;

    for (i = 0; i < sizeof(demos) / sizeof(demos[0]); i++) {
        if (argc == 2 && str_equal(argv[1], demos[i].name)) {
            if (!demo_start(demos[i].mode)) {
                uart_puts("The demo is still running\n");
            }
            return;
        }
    }

    for (i = 0; i < sizeof(demos) / sizeof(demos[0]); i++) {
        uart_puts("demo ");
        uart_puts(demos[i].name);
        uart_puts(": ");
        uart_puts(demos[i].help);
        uart_puts("\n");
    }
}

static char read_char() {
    char c;

    // The receive interrupt fills the buffer. While it is empty, let the
    // other tasks run.
    while (!uart_try_getc(&c)) task_yield();
    return c;
}

// Read until Enter. The terminal does not show typed keys by itself, so
// every accepted character is sent back (echo).
static void read_line(char *line) {
    static char prev;           // Last character, kept between lines
    int len = 0;

    while (1) {
        char c = read_char();
        int after_cr = (prev == '\r');

        prev = c;
        if (c == '\n' && after_cr) continue;    // CR LF is a single Enter

        if (c == '\r' || c == '\n') {
            uart_puts("\n");
            line[len] = '\0';
            return;
        }

        if (c == '\b' || c == 0x7F) {           // Backspace sends either one
            if (len > 0) {
                len--;
                uart_puts("\b \b");             // Back, overwrite, back
            }
        } else if (c >= ' ' && c <= '~' && len < LINE_SIZE - 1) {
            line[len++] = c;
            uart_putc(c);
        }
    }
}

// Split the line in place: spaces become '\0', and argv points to each word.
// Returns the number of words, or -1 if there are more than ARGS_MAX.
static int split_words(char *line, char **argv) {
    int argc = 0;

    while (1) {
        while (*line == ' ') *line++ = '\0';
        if (*line == '\0') return argc;
        if (argc == ARGS_MAX) return -1;

        argv[argc++] = line;
        while (*line != ' ' && *line != '\0') line++;
    }
}

static void execute(int argc, char **argv) {
    unsigned int i;

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(argv[0], commands[i].name)) {
            commands[i].run(argc, argv);
            return;
        }
    }
    uart_puts("Unknown command: ");
    uart_puts(argv[0]);
    uart_puts(" (try help)\n");
}

void shell_run() {
    char line[LINE_SIZE];
    char *argv[ARGS_MAX];

    while (1) {
        int argc;

        uart_puts("saiOS> ");
        read_line(line);
        argc = split_words(line, argv);

        if (argc < 0) {
            uart_puts("Too many words\n");
        } else if (argc > 0) {
            execute(argc, argv);
        }
    }
}
