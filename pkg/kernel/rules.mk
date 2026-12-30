B:=\
    $(DIR_PKG)/kernel/src/$(KERNEL) \

N:=\
    $(DIR_PKG)/kernel/src/$(KERNEL).map \

O:=\
    $(DIR_PKG)/kernel/src/abi.o \
    $(DIR_PKG)/kernel/src/binary.o \
    $(DIR_PKG)/kernel/src/core.o \
    $(DIR_PKG)/kernel/src/debug.o \
    $(DIR_PKG)/kernel/src/frame.o \
    $(DIR_PKG)/kernel/src/kernel.o \
    $(DIR_PKG)/kernel/src/link.o \
    $(DIR_PKG)/kernel/src/mailbox.o \
    $(DIR_PKG)/kernel/src/memsrv.o \
    $(DIR_PKG)/kernel/src/mmap.o \
    $(DIR_PKG)/kernel/src/namesrv.o \
    $(DIR_PKG)/kernel/src/page.o \
    $(DIR_PKG)/kernel/src/board.o \
    $(DIR_PKG)/kernel/src/pool.o \
    $(DIR_PKG)/kernel/src/schedule.o \
    $(DIR_PKG)/kernel/src/node.o \
    $(DIR_PKG)/kernel/src/service.o \
    $(DIR_PKG)/kernel/src/task.o \
    $(DIR_PKG)/kernel/src/unit.o \

L:=\
    $(DIR_LIB)/$(PLATFORM)/$(PLATFORM).a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/binary/binary.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_PKG)/kernel/src/$(ARCH)/rules.mk
include $(DIR_MK)/kbin.mk
