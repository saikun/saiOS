#include "mmu.h"
#include "lock.h"
#include "page.h"
#include "platform.h"

// Translation uses the upper bits of a virtual address as table indexes:
//
//   31        20 19       12 11         0
//   [ L1 index ][ L2 index ][  offset   ]
//
// An L1 entry covers 1 MB. It either maps the whole 1 MB directly (section),
// or points to an L2 table, whose entries map 4 KB each (small page).
// An entry of 0 means "not mapped".

#define L1_ENTRIES 4096                 // 4096 x 1 MB = 4 GB
#define L2_ENTRIES 256                  // 256 x 4 KB = 1 MB
#define SECTION_SIZE 0x100000

// The lowest two bits of an L1 entry are its type
#define L1_TYPE_MASK 3
#define L1_TABLE     1
#define L1_SECTION   2

// Other bits. The kernel may read and write (AP = 01), user mode may not.
// RAM is "normal, uncached". For devices the CPU must keep every access and
// its order (strongly ordered), which is what all-zero type bits mean.
#ifdef TARGET_RPI3
// ARMv7 format
#define L1_TABLE_BITS  L1_TABLE
#define SECTION_RAM    (L1_SECTION | (1 << 10) | (1 << 12))    // AP, TEX = 1
#define SECTION_DEVICE (L1_SECTION | (1 << 10) | (1 << 4))     // AP, no execute
#define PAGE_RAM       (2 | (1 << 4) | (1 << 6))               // AP, TEX = 1
#else
// ARMv5 format: bit 4 of L1 entries must be 1, there are no TEX and no-execute
// bits, and a small page has one AP field for each of its four 1 KB parts
#define L1_TABLE_BITS  (L1_TABLE | (1 << 4))
#define SECTION_RAM    (L1_SECTION | (1 << 10) | (1 << 4))
#define SECTION_DEVICE SECTION_RAM
#define PAGE_RAM       (2 | 0x550)
#endif

// The CPU requires the L1 table to be aligned to its size, 16 KB
static unsigned int l1_table[L1_ENTRIES] __attribute__((aligned(16384)));
static struct lock table_lock;

// Wait until earlier memory writes are done, so the MMU sees the new entry
static void write_barrier() {
#ifdef TARGET_RPI3
    __asm__ volatile("dsb" : : : "memory");
#else
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r"(0) : "memory");
#endif
}

// Make the following instructions use the new MMU state
static void instruction_barrier() {
#ifdef TARGET_RPI3
    __asm__ volatile("isb" : : : "memory");
#endif
}

// The CPU remembers recent translations in the TLB. After an entry changes,
// the old translation must be thrown away.
static void tlb_forget(unsigned int virt) {
    write_barrier();
    __asm__ volatile("mcr p15, 0, %0, c8, c7, 1" : : "r"(virt) : "memory");
    write_barrier();
    instruction_barrier();
}

static void map_sections(unsigned int start, unsigned int end, unsigned int bits) {
    unsigned int addr;

    for (addr = start; addr < end; addr += SECTION_SIZE) {
        l1_table[addr / SECTION_SIZE] = addr | bits;
    }
}

void mmu_init() {
    unsigned int sctlr;

    // l1_table is in .bss, so all entries start as 0 (not mapped)
    map_sections(0, RAM_END, SECTION_RAM);
    map_sections(DEVICE_START, DEVICE_END, SECTION_DEVICE);
    write_barrier();

#ifdef TARGET_RPI3
    // TTBCR = 0: short table format, and TTBR0 for all addresses
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 2" : : "r"(0));
#endif
    // TTBR0: where the L1 table is
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 0" : : "r"(l1_table));
    // DACR: check the access permissions for domain 0, which we always use
    __asm__ volatile("mcr p15, 0, %0, c3, c0, 0" : : "r"(1));
    instruction_barrier();
    // Empty the whole TLB
    __asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r"(0));
    write_barrier();
    instruction_barrier();

    // SCTLR: the CPU's main control register
    __asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
#ifdef TARGET_RPI3
    sctlr &= ~((1u << 28) | (1u << 29));    // TRE, AFE: use the plain format
    sctlr &= ~((1u << 19) | (1u << 20));    // WXN, UWXN: writable RAM may run
#endif
    sctlr &= ~(1u << 2);                    // C: data cache stays off
    sctlr |= 1;                             // M: MMU on
    __asm__ volatile("mcr p15, 0, %0, c1, c0, 0" : : "r"(sctlr) : "memory");
    instruction_barrier();
    // We continue at the same address, because the kernel is mapped to itself
}

// Find the L2 entry for virt. Returns 0 if there is no L2 table.
static volatile unsigned int *find_l2_entry(unsigned int virt) {
    unsigned int l1_entry = l1_table[virt >> 20];
    unsigned int *l2_table;

    if ((l1_entry & L1_TYPE_MASK) != L1_TABLE) return 0;
    l2_table = (unsigned int *)(l1_entry & ~0x3FFu);
    return &l2_table[(virt >> 12) & (L2_ENTRIES - 1)];
}

// Create an empty L2 table for the 1 MB around virt
static int add_l2_table(unsigned int virt) {
    unsigned int *l2_table;
    int i;

    if (l1_table[virt >> 20] != 0) return 0;    // Already used by a section

    // The table needs only 1 KB. Using a whole page keeps this simple.
    l2_table = page_alloc();
    if (!l2_table) return 0;
    for (i = 0; i < L2_ENTRIES; i++) l2_table[i] = 0;
    write_barrier();                            // Clear it before it is used

    l1_table[virt >> 20] = (unsigned int)l2_table | L1_TABLE_BITS;
    write_barrier();
    return 1;
}

int mmu_map_page(unsigned int virt, unsigned int phys) {
    volatile unsigned int *entry;

    if (virt % PAGE_SIZE != 0 || phys % PAGE_SIZE != 0) return 0;

    lock_acquire(&table_lock);
    entry = find_l2_entry(virt);
    if (!entry && add_l2_table(virt)) entry = find_l2_entry(virt);
    if (entry) {
        *entry = 0;                             // Remove the old mapping first
        tlb_forget(virt);
        *entry = phys | PAGE_RAM;
        write_barrier();
        instruction_barrier();
    }
    lock_release(&table_lock);
    return entry != 0;
}

void mmu_unmap_page(unsigned int virt) {
    volatile unsigned int *entry;

    lock_acquire(&table_lock);
    entry = find_l2_entry(virt);
    if (entry) {
        *entry = 0;
        tlb_forget(virt);
    }
    lock_release(&table_lock);
}
