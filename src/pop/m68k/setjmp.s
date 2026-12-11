.section .text

.global setjmp
setjmp:
    move.l 4(%sp), %a0
    movem.l %d2-%d7/%a2-%a6, (%a0)
    lea 4(%sp), %a1
    move.l %a1, 44(%a0)
    move.l (%sp), 48(%a0)
    moveq #0, %d0
    rts

.global longjmp
longjmp:
    move.l 4(%sp), %a0
    movem.l (%a0), %d2-%d7/%a2-%a6
    move.l 44(%a0), %sp
    move.l 48(%a0), %a1
    moveq #1, %d0
    jmp (%a1)

