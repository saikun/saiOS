@ Exception vectors and the assembly entry points behind them.

    .global vectors

    @ The CPU jumps to a fixed slot in this table for each exception.
    @ The table is position independent because QEMU copies it to address 0.
    .align 5                 @ VBAR needs 32-byte alignment
vectors:
    ldr pc, addr_reset       @ 0x00 Reset
    ldr pc, addr_undef       @ 0x04 Undefined instruction
    ldr pc, addr_svc         @ 0x08 Supervisor call
    ldr pc, addr_pabort      @ 0x0c Prefetch abort
    ldr pc, addr_dabort      @ 0x10 Data abort
    ldr pc, addr_unused      @ 0x14 Unused
    ldr pc, addr_irq         @ 0x18 IRQ
    ldr pc, addr_fiq         @ 0x1c FIQ
addr_reset:  .word unused_entry
addr_undef:  .word undef_entry
addr_svc:    .word svc_entry
addr_pabort: .word pabort_entry
addr_dabort: .word dabort_entry
addr_unused: .word unused_entry
addr_irq:    .word irq_entry
addr_fiq:    .word fiq_entry

@ On entry the CPU has already saved the old CPSR to SPSR_irq, put
@ (interrupted address + 4) in lr, switched to IRQ mode and masked IRQs.
irq_entry:
    sub lr, lr, #4               @ Address to return to
    push {r0-r3, r12, lr}        @ Registers a C function may destroy
    bl irq_dispatch              @ C code: find and run the handler
    ldmfd sp!, {r0-r3, r12, pc}^ @ Restore; ^ also restores CPSR from SPSR

@ Unexpected exceptions: report the type and address, then stop.
undef_entry:
    sub r1, lr, #4
    mov r0, #1
    b fatal
svc_entry:
    sub r1, lr, #4
    mov r0, #2
    b fatal
pabort_entry:
    sub r1, lr, #4
    mov r0, #3
    b fatal
dabort_entry:
    sub r1, lr, #8
    mov r0, #4
    b fatal
fiq_entry:
    sub r1, lr, #4
    mov r0, #7
    b fatal
unused_entry:
    mov r1, #0
    mov r0, #0
fatal:
    msr cpsr_c, #0xd3            @ Back to SVC mode, IRQ/FIQ masked
    ldr sp, =0x8000              @ We never return, so reuse the stack
    bl exception_fatal
fatal_hang:
    b fatal_hang
