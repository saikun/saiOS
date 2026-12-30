#include "memdemo.h"
#include "console.h"
#include "mmu.h"
#include "page.h"
#include "platform.h"
#include "uart.h"

// Makes memory allocation and address translation visible.

// Virtual addresses without any RAM or device behind them, on both machines
#define DEMO_VIRT  0x80000000
#define FAULT_VIRT 0x90000000

static void print_value(const char *label, unsigned int val) {
    uart_puts(label);
    print_hex(val);
    uart_puts("\n");
}

static void print_free_pages() {
    uart_puts("Free pages: ");
    print_dec(page_free_count());
    uart_puts("\n");
}

void memdemo_pages() {
    void *a, *b, *c;

    print_free_pages();
    a = page_alloc();
    b = page_alloc();
    print_value("Allocate A: ", (unsigned int)a);
    print_value("Allocate B: ", (unsigned int)b);
    print_free_pages();

    page_free(a);
    uart_puts("Free A\n");
    c = page_alloc();
    print_value("Allocate C: ", (unsigned int)c);   // The page that A had

    page_free(b);
    page_free(c);
    uart_puts("Free B and C\n");
    print_free_pages();
}

void memdemo_map() {
    // The kernel's RAM is mapped to itself, so these pointers are physical
    // addresses, and can also be used directly
    unsigned int *page1 = page_alloc();
    unsigned int *page2 = page_alloc();
    volatile unsigned int *virt = (volatile unsigned int *)DEMO_VIRT;

    if (!page1 || !page2) {
        uart_puts("Out of memory\n");
        goto out;
    }
    *page1 = 0x11111111;
    *page2 = 0x22222222;
    print_value("Physical page 1: ", (unsigned int)page1);
    print_value("Physical page 2: ", (unsigned int)page2);
    print_value("Virtual address: ", DEMO_VIRT);

    if (!mmu_map_page(DEMO_VIRT, (unsigned int)page1)) {
        uart_puts("Mapping failed\n");
        goto out;
    }
    print_value("Virtual -> page 1, read:  ", *virt);

    mmu_map_page(DEMO_VIRT, (unsigned int)page2);   // The L2 table exists now
    print_value("Virtual -> page 2, read:  ", *virt);

    *virt = 0x33333333;
    print_value("Write to virtual:         ", 0x33333333);
    print_value("Read page 2 directly:     ", *(volatile unsigned int *)page2);

    mmu_unmap_page(DEMO_VIRT);
out:
    page_free(page1);           // Ignores 0
    page_free(page2);
}

void memdemo_fault() {
    print_value("Reading unmapped address ", FAULT_VIRT);
    uart_puts("saiOS will stop. Restart it afterwards.\n");
    print_value("Read: ", REG(FAULT_VIRT));         // Never printed
}
