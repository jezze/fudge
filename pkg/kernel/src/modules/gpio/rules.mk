M:=\
    $(DIR_PKG)/kernel/src/modules/gpio/gpio.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/gpio/gpio.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/gpio/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
