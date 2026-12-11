.section .text

.global setjmp
.type setjmp, %function
setjmp:
    mov r12, sp
    stmia r0, {r4-r12, lr}
    mov r0, #0
    bx lr

.global longjmp
.type longjmp, %function
longjmp:
    ldmia r0, {r4-r12, lr}
    mov sp, r12
    mov r0, #1
    bx lr

