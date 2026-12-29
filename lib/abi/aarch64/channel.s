.section .text

.globl channel_send_fmt
channel_send_fmt:
    stp x29, x30, [sp, #-64]!
    str x3, [sp, #24]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    add x3, sp, #24
    bl channel_send_fmtv
    ldp x29, x30, [sp], #64
    ret

.globl channel_notify
channel_notify:
    stp x29, x30, [sp, #-64]!
    str x3, [sp, #24]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    add x3, sp, #24
    bl channel_notifyv
    ldp x29, x30, [sp], #64
    ret

