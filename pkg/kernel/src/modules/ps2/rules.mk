M:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ps2/bus.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2-keyboard.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2-keyboard.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ps2/keyboard.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2-mouse.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ps2/ps2-mouse.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ps2/mouse.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
