.global _start
_start:
#ifdef TARGET_RPI3
    @ Raspberry Pi 3 has 4 cores. Halt all cores except core 0.
    mrc p15, 0, r1, c0, c0, 5
    and r1, r1, #3
    cmp r1, #0
    bne hang
#endif

    @ Remember the CPU mode we were started in (passed to main later)
    mrs r4, cpsr
    and r4, r4, #0x1f

#ifdef TARGET_RPI3
    @ The firmware normally starts us in HYP mode (0x1a). Normal IRQ handling
    @ needs SVC mode, so "return" from HYP into SVC with IRQ/FIQ masked.
    .arch_extension virt
    cmp r4, #0x1a
    bne in_svc
    ldr r0, =0x1d3           @ SVC mode, A/I/F masked
    msr spsr_cxsf, r0        @ State to load on eret
    ldr r0, =in_svc
    msr elr_hyp, r0          @ Address to jump to on eret
    eret
in_svc:
#endif

    @ Each CPU mode has its own sp. Set the IRQ stack, then the SVC stack.
    msr cpsr_c, #0xd2        @ IRQ mode, IRQ/FIQ masked
    ldr sp, =0x4000
    msr cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked
    ldr sp, =0x8000

    @ Clear .bss (uninitialized global variables must start as zero)
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
clear_bss:
    cmp r0, r1
    strlo r2, [r0], #4       @ Store zero, then advance r0 by 4
    blo clear_bss

    @ Tell the CPU where the exception vectors are
#ifdef TARGET_RPI3
    mrc p15, 0, r0, c1, c0, 0
    bic r0, r0, #(1 << 13)   @ SCTLR.V = 0: use VBAR, not the high vectors
    mcr p15, 0, r0, c1, c0, 0
    ldr r0, =vectors
    mcr p15, 0, r0, c12, c0, 0   @ VBAR = vectors
    isb
#else
    @ ARM926 has no VBAR. Vectors are fixed at address 0, so copy them there.
    ldr r0, =vectors
    mov r1, #0
    ldmia r0!, {r5-r12}      @ 8 instructions
    stmia r1!, {r5-r12}
    ldmia r0!, {r5-r12}      @ 8 addresses used by those instructions
    stmia r1!, {r5-r12}
#endif

    mov r0, r4               @ First argument of main: boot mode
    BL  main                 @ Jump to C main function
hang:
    B   hang                 @ Infinite loop
