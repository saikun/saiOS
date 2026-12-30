.global context_switch

@ void context_switch(unsigned int *old_sp, unsigned int new_sp)
@
@ Called by the old task, returns in the new task. This is an ordinary function
@ call, so the C compiler already expects r0-r3 and r12 to be destroyed.
@ Only the registers that a function must preserve are saved.
context_switch:
    push {r4-r11, lr}        @ Save on the old stack. lr = return address
    str sp, [r0]             @ *old_sp = sp
    mov sp, r1               @ From here on, we use the new task's stack
    pop {r4-r11, pc}         @ Restore, and return to the new task's caller
