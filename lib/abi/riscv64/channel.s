.section .text

.globl channel_send_fmt
channel_send_fmt:
    addi sp, sp, -48
    sd ra, 0(sp)
    sd a3, 8(sp)
    sd a4, 16(sp)
    sd a5, 24(sp)
    sd a6, 32(sp)
    sd a7, 40(sp)
    addi a3, sp, 8
    call channel_send_fmtv
    ld ra, 0(sp)
    addi sp, sp, 48
    ret

.globl channel_notify
channel_notify:
    addi sp, sp, -48
    sd ra, 0(sp)
    sd a3, 8(sp)
    sd a4, 16(sp)
    sd a5, 24(sp)
    sd a6, 32(sp)
    sd a7, 40(sp)
    addi a3, sp, 8
    call channel_notifyv
    ld ra, 0(sp)
    addi sp, sp, 48
    ret

