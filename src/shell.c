#include "shell.h"
#include "console.h"
#include "demo.h"
#include "fs.h"
#include "memdemo.h"
#include "str.h"
#include "task.h"
#include "timer.h"
#include "uart.h"

// A minimal shell: read one line, split it into words, run the command.

#define LINE_SIZE 64            // Including the terminating '\0'
#define ARGS_MAX  16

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

static void print_fs_error(enum fs_result result) {
    switch (result) {
    case FS_OK:             break;
    case FS_NOT_FOUND:      uart_puts("File not found\n"); break;
    case FS_BAD_NAME:       uart_puts("The file name is too long\n"); break;
    case FS_TOO_MANY_FILES: uart_puts("Too many files\n"); break;
    case FS_DISK_FULL:      uart_puts("Not enough free blocks\n"); break;
    }
}

// Join the words after the file name into one line of text. It always fits,
// because the words come from a line of at most LINE_SIZE - 1 characters.
static unsigned int join_text(int argc, char **argv, char *text) {
    unsigned int len = 0;
    int i;

    for (i = 2; i < argc; i++) {
        const char *word = argv[i];

        while (*word) text[len++] = *word++;
        text[len++] = (i < argc - 1) ? ' ' : '\n';
    }
    return len;                 // 0 if there was no text: an empty file
}

static void cmd_ls(int argc, char **argv) {
    fs_list();
}

static void cmd_write(int argc, char **argv) {
    char text[LINE_SIZE];

    if (argc < 2) {
        uart_puts("Usage: write FILE TEXT\n");
        return;
    }
    print_fs_error(fs_write(argv[1], text, join_text(argc, argv, text)));
}

static void cmd_append(int argc, char **argv) {
    char text[LINE_SIZE];

    if (argc < 3) {
        uart_puts("Usage: append FILE TEXT\n");
        return;
    }
    print_fs_error(fs_append(argv[1], text, join_text(argc, argv, text)));
}

static void cmd_cat(int argc, char **argv) {
    char buf[33];               // 32 bytes at a time, and '\0'
    unsigned int offset = 0;

    if (argc != 2) {
        uart_puts("Usage: cat FILE\n");
        return;
    }
    while (1) {
        int count = fs_read(argv[1], offset, buf, sizeof(buf) - 1);

        if (count < 0) print_fs_error(FS_NOT_FOUND);
        if (count <= 0) return;
        buf[count] = '\0';
        uart_puts(buf);
        offset += count;
    }
}

static void cmd_rm(int argc, char **argv) {
    if (argc != 2) {
        uart_puts("Usage: rm FILE\n");
        return;
    }
    print_fs_error(fs_remove(argv[1]));
}

// To add a command, write a function and add one line here
static const struct command commands[] = {
    { "help",   "Show this list",             cmd_help },
    { "echo",   "Print the arguments",        cmd_echo },
    { "uptime", "Show seconds since startup", cmd_uptime },
    { "clear",  "Clear the screen",           cmd_clear },
    { "demo",   "Run two tasks. Type demo for the list", cmd_demo },
    { "ls",     "List the files and their blocks", cmd_ls },
    { "write",  "write FILE TEXT: create or replace a file", cmd_write },
    { "append", "append FILE TEXT: add a line to a file", cmd_append },
    { "cat",    "cat FILE: show the contents", cmd_cat },
    { "rm",     "rm FILE: delete a file",      cmd_rm },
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
