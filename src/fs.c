#include "fs.h"
#include "console.h"
#include "lock.h"
#include "str.h"

// The "disk" is an array of small blocks. A file uses as many blocks as it
// needs, and they do not have to be next to each other. next_block tells which
// block follows each one, so a file is a chain of blocks:
//
//   files[0].first = 0,  next_block[0] = 3,  next_block[3] = BLOCK_END
//   -> the file's contents are in block 0, then block 3
//
// The FAT file system of an SD card uses the same idea. Real blocks are larger
// (512 bytes or more). Ours are tiny so that short files already need several.

#define BLOCK_SIZE  32
#define BLOCK_COUNT 128
#define DISK_SIZE   (BLOCK_SIZE * BLOCK_COUNT)
#define FILES_MAX   16

// Special values in next_block. Others are block numbers.
#define BLOCK_END  (-1)         // Last block of a file
#define BLOCK_FREE (-2)         // Not used by any file

struct file {
    char name[FS_NAME_SIZE];    // Empty = this entry is not used
    unsigned int size;          // In bytes. The last block may be partly used
    int first;                  // First block, or BLOCK_END if size is 0
};

static struct file files[FILES_MAX];    // The directory
static int next_block[BLOCK_COUNT];
static char blocks[BLOCK_COUNT][BLOCK_SIZE];

static struct lock fs_lock;     // Protects everything above

void fs_init() {
    int i;

    for (i = 0; i < FILES_MAX; i++) files[i].name[0] = '\0';
    for (i = 0; i < BLOCK_COUNT; i++) next_block[i] = BLOCK_FREE;
}

// The static functions below expect the caller to hold fs_lock

static struct file *find_file(const char *name) {
    int i;

    if (name[0] == '\0') return 0;      // Would match an unused entry
    for (i = 0; i < FILES_MAX; i++) {
        if (str_equal(files[i].name, name)) return &files[i];
    }
    return 0;
}

static struct file *find_unused_entry() {
    int i;

    for (i = 0; i < FILES_MAX; i++) {
        if (files[i].name[0] == '\0') return &files[i];
    }
    return 0;
}

static unsigned int count_free_blocks() {
    unsigned int count = 0;
    int i;

    for (i = 0; i < BLOCK_COUNT; i++) {
        if (next_block[i] == BLOCK_FREE) count++;
    }
    return count;
}

static unsigned int blocks_needed(unsigned int size) {
    return (size + BLOCK_SIZE - 1) / BLOCK_SIZE;    // Round up
}

// Give back all blocks of a file. The bytes stay in the blocks until another
// file overwrites them. This is why deleted files can often be recovered.
static void free_blocks(struct file *f) {
    int block = f->first;

    while (block != BLOCK_END) {
        int next = next_block[block];

        next_block[block] = BLOCK_FREE;
        block = next;
    }
    f->first = BLOCK_END;
    f->size = 0;
}

// Add an unused block to the end of a file and return it.
// The caller has already checked that one is free.
static int add_block(struct file *f, int last) {
    int block = 0;

    while (next_block[block] != BLOCK_FREE) block++;

    next_block[block] = BLOCK_END;
    if (last == BLOCK_END) {
        f->first = block;               // The file had no blocks
    } else {
        next_block[last] = block;
    }
    return block;
}

static void append_data(struct file *f, const char *data, unsigned int size) {
    int last = f->first;
    unsigned int i;

    // Follow the chain to the last block
    while (last != BLOCK_END && next_block[last] != BLOCK_END) {
        last = next_block[last];
    }

    for (i = 0; i < size; i++) {
        unsigned int pos = f->size % BLOCK_SIZE;

        if (pos == 0) last = add_block(f, last);    // The last block is full
        blocks[last][pos] = data[i];
        f->size++;
    }
}

static enum fs_result store(const char *name, const char *data,
                            unsigned int size, int replace) {
    struct file *f = find_file(name);
    unsigned int old_size = f ? f->size : 0;
    unsigned int new_size;
    unsigned int len = str_length(name);
    unsigned int i;

    // Check everything first, so that an error leaves the disk unchanged
    if (len == 0 || len >= FS_NAME_SIZE) return FS_BAD_NAME;
    if (size > DISK_SIZE) return FS_DISK_FULL;
    new_size = replace ? size : old_size + size;
    if (blocks_needed(new_size) > blocks_needed(old_size) + count_free_blocks()) {
        return FS_DISK_FULL;
    }

    if (!f) {
        f = find_unused_entry();
        if (!f) return FS_TOO_MANY_FILES;
        for (i = 0; i <= len; i++) f->name[i] = name[i];    // With the '\0'
        f->size = 0;
        f->first = BLOCK_END;
    }

    if (replace) free_blocks(f);
    append_data(f, data, size);
    return FS_OK;
}

enum fs_result fs_write(const char *name, const char *data, unsigned int size) {
    enum fs_result result;

    lock_acquire(&fs_lock);
    result = store(name, data, size, 1);
    lock_release(&fs_lock);
    return result;
}

enum fs_result fs_append(const char *name, const char *data, unsigned int size) {
    enum fs_result result;

    lock_acquire(&fs_lock);
    result = store(name, data, size, 0);
    lock_release(&fs_lock);
    return result;
}

int fs_read(const char *name, unsigned int offset, char *buf, unsigned int size) {
    struct file *f;
    int count = -1;

    lock_acquire(&fs_lock);
    f = find_file(name);
    if (f) {
        int block = f->first;
        unsigned int pos;

        count = 0;
        // Walk the file from the start, because each block only knows the next
        for (pos = 0; pos < f->size && count < size; pos++) {
            if (pos > 0 && pos % BLOCK_SIZE == 0) block = next_block[block];
            if (pos >= offset) buf[count++] = blocks[block][pos % BLOCK_SIZE];
        }
    }
    lock_release(&fs_lock);
    return count;
}

enum fs_result fs_remove(const char *name) {
    struct file *f;

    lock_acquire(&fs_lock);
    f = find_file(name);
    if (f) {
        free_blocks(f);
        f->name[0] = '\0';
    }
    lock_release(&fs_lock);
    return f ? FS_OK : FS_NOT_FOUND;
}

void fs_list() {
    int i;

    lock_acquire(&fs_lock);
    for (i = 0; i < FILES_MAX; i++) {
        int block;

        if (files[i].name[0] == '\0') continue;

        uart_puts(files[i].name);
        uart_puts(": ");
        print_dec(files[i].size);
        uart_puts(" bytes, blocks:");
        for (block = files[i].first; block != BLOCK_END; block = next_block[block]) {
            uart_puts(" ");
            print_dec(block);
        }
        uart_puts("\n");
    }
    print_dec(count_free_blocks());
    uart_puts(" of ");
    print_dec(BLOCK_COUNT);
    uart_puts(" blocks free (");
    print_dec(BLOCK_SIZE);
    uart_puts(" bytes each)\n");
    lock_release(&fs_lock);
}
