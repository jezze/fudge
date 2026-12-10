.section .text

.global channel_send_fmt
.type channel_send_fmt, %function
channel_send_fmt:
    push {r3}
    push {lr}
    add r3, sp, #4
    bl channel_send_fmtv
    pop {lr}
    add sp, sp, #4
    bx lr

.global channel_notify
.type channel_notify, %function
channel_notify:
    push {r3}
    push {lr}
    add r3, sp, #4
    bl channel_notifyv
    pop {lr}
    add sp, sp, #4
    bx lr

