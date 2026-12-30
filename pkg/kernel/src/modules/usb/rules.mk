M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/bus.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-keyboard.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-keyboard.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/keyboard.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-mouse.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-mouse.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/mouse.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-gamepad.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-gamepad.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/gamepad.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-xinput.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-xinput.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/xinput.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-block.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-block.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/block.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk

M:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-network.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/usb/usb-network.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/usb/network.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
