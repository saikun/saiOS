/* linker/qemu.ld */
ENTRY(_start)
SECTIONS
{
    . = 0x10000;          /* Memory start address for VersatilePB */
    .text : { *(.text) }  /* Code section */
    .data : { *(.data) }  /* Data section */
    . = ALIGN(4);
    __bss_start = .;      /* boot.s clears this range to zero */
    .bss  : { *(.bss) *(COMMON) }  /* Uninitialized variables */
    . = ALIGN(4);
    __bss_end = .;
}
ASSERT(__bss_end <= 0x100000, "The kernel overlaps PAGE_POOL_START")

