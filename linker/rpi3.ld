/* linker/rpi3.ld */
ENTRY(_start)
SECTIONS
{
    . = 0x8000;           /* Memory start address for Raspberry Pi */
    .text : { *(.text) }  /* Code section */
    .data : { *(.data) }  /* Data section */
    . = ALIGN(4);
    __bss_start = .;      /* boot.s clears this range to zero */
    .bss  : { *(.bss) *(COMMON) }  /* Uninitialized variables */
    . = ALIGN(4);
    __bss_end = .;
}
ASSERT(__bss_end <= 0x100000, "The kernel overlaps PAGE_POOL_START")

