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
    cmp r0, #0                   @ Must the interrupted task give up the CPU?
    bne preempt
    ldmfd sp!, {r0-r3, r12, pc}^ @ Restore; ^ also restores CPSR from SPSR

@ Make the interrupted task call task_yield, although it did not ask to.
@ The IRQ stack is shared by all tasks, so first move the saved registers to
@ the task's own stack. They stay there until the task runs again.
@ r4-r11 still hold the task's values. context_switch saves them.
preempt:
    mrs r0, spsr                 @ The task's CPSR
    mov r1, sp                   @ r1 = registers saved by irq_entry
    add sp, sp, #24              @ Empty the IRQ stack (contents stay valid
                                 @ because IRQs are masked)
    msr cpsr_c, #0xd3            @ SVC mode, still masked: sp, lr = the task's
    ldr r2, [r1, #20]            @ Address to return to
    push {r2}
    push {lr}
    ldmia r1, {r1-r3, r12, lr}   @ The task's r0, r1, r2, r3, r12
    push {r1-r3, r12, lr}
    push {r0}
    and r1, sp, #4               @ C functions need sp to be a multiple of 8
    sub sp, sp, r1
    push {r1, r2}                @ Remember the adjustment (r2 is a filler)

    bl task_yield                @ Other tasks run here

    pop {r1, r2}
    add sp, sp, r1
    pop {r0}
    msr spsr_cxsf, r0
    ldmfd sp!, {r0-r3, r12, lr, pc}^ @ Continue the task where it was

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
