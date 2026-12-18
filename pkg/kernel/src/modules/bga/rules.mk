M:=\
    $(DIR_PKG)/kernel/src/modules/bga/bga.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/bga/bga.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/bga/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
