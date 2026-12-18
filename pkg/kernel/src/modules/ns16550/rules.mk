M:=\
    $(DIR_PKG)/kernel/src/modules/ns16550/ns16550.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ns16550/ns16550.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ns16550/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
