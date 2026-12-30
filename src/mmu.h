#ifndef MMU_H
#define MMU_H

// The MMU translates every address the CPU uses (virtual) into the address
// that reaches RAM or a device (physical), by looking it up in page tables.

// Turn the MMU on. RAM and devices keep their addresses (virtual = physical).
// Everything else is unmapped: using it causes a data abort.
void mmu_init();

// Make a 4 KB virtual page refer to a physical page, replacing any previous
// mapping. Both addresses must be multiples of 4 KB. Returns 1, or 0 if there
// is no memory for a table or virt lies in the area mapped by mmu_init.
int mmu_map_page(unsigned int virt, unsigned int phys);

void mmu_unmap_page(unsigned int virt);

#endif
