#include "page.h"
#include "irq.h"
#include "platform.h"

// Free pages form a linked list. A free page has no other use, so the link to
// the next free page is stored in the page itself. No extra table is needed.
struct free_page {
    struct free_page *next;
};

static struct free_page *free_list;
static unsigned int free_count;

void page_init() {
    unsigned int addr;

    // From the last page to the first, so the lowest address is handed out first
    for (addr = PAGE_POOL_END; addr > PAGE_POOL_START; addr -= PAGE_SIZE) {
        page_free((void *)(addr - PAGE_SIZE));
    }
}

void *page_alloc() {
    unsigned int state = irq_save();    // Another task may use the list too
    struct free_page *page = free_list;

    if (page) {
        free_list = page->next;         // Take the first page off the list
        free_count--;
    }
    irq_restore(state);
    return page;
}

void page_free(void *ptr) {
    struct free_page *page = ptr;
    unsigned int addr = (unsigned int)ptr;
    unsigned int state;

    // Ignore anything that cannot be one of our pages
    if (addr < PAGE_POOL_START || addr >= PAGE_POOL_END) return;
    if (addr % PAGE_SIZE != 0) return;

    state = irq_save();
    page->next = free_list;             // Put it at the front of the list
    free_list = page;
    free_count++;
    irq_restore(state);
}

unsigned int page_free_count() {
    return free_count;
}
