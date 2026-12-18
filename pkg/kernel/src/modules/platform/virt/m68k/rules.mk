M:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/platform.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/platform.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/m68k/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/virt-timer.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/virt-timer.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/platform/virt/m68k/timer.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
