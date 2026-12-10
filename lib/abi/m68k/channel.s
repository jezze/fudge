.section .text

# channel_send_fmt(a, b, fmt, ...) calls channel_send_fmtv(a, b, fmt, args), args pointing at the
# variadic arguments, which follow fmt on the stack
.global channel_send_fmt
channel_send_fmt:
    lea 16(%sp), %a0
    move.l %a0, -(%sp)
    move.l 16(%sp), -(%sp)
    move.l 16(%sp), -(%sp)
    move.l 16(%sp), -(%sp)
    jsr channel_send_fmtv
    lea 16(%sp), %sp
    rts

.global channel_notify
channel_notify:
    lea 16(%sp), %a0
    move.l %a0, -(%sp)
    move.l 16(%sp), -(%sp)
    move.l 16(%sp), -(%sp)
    move.l 16(%sp), -(%sp)
    jsr channel_notifyv
    lea 16(%sp), %sp
    rts

