.section .text

.globl channel_send_fmt
channel_send_fmt:
    stp x29, x30, [sp, #-64]!
    stp x3, x4, [sp, #16]
    stp x5, x6, [sp, #32]
    str x7, [sp, #48]
    add x3, sp, #16
    bl channel_send_fmtv
    ldp x29, x30, [sp], #64
    ret

.globl channel_notify
channel_notify:
    stp x29, x30, [sp, #-64]!
    stp x3, x4, [sp, #16]
    stp x5, x6, [sp, #32]
    str x7, [sp, #48]
    add x3, sp, #16
    bl channel_notifyv
    ldp x29, x30, [sp], #64
    ret

