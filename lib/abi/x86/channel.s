.code32

.section .text

.global channel_send_fmt
channel_send_fmt:
    leal 16(%esp), %eax
    pushl %eax
    pushl 16(%esp)
    pushl 16(%esp)
    pushl 16(%esp)
    call channel_send_fmtv
    addl $16, %esp
    ret

.global channel_notify
channel_notify:
    leal 16(%esp), %eax
    pushl %eax
    pushl 16(%esp)
    pushl 16(%esp)
    pushl 16(%esp)
    call channel_notifyv
    addl $16, %esp
    ret

