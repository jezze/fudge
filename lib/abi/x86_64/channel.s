.code64

.section .text

.global channel_send_fmt
channel_send_fmt:
    popq %r11
    pushq %r9
    pushq %r8
    pushq %rcx
    movq %rsp, %rcx
    pushq %r11
    call channel_send_fmtv
    popq %r11
    addq $24, %rsp
    pushq %r11
    ret

.global channel_notify
channel_notify:
    popq %r11
    pushq %r9
    pushq %r8
    pushq %rcx
    movq %rsp, %rcx
    pushq %r11
    call channel_notifyv
    popq %r11
    addq $24, %rsp
    pushq %r11
    ret

