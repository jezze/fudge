M:=\
    $(DIR_PKG)/kernel/src/modules/uart/uart.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/uart/uart.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/uart/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
