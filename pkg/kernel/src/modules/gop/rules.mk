M:=\
    $(DIR_PKG)/kernel/src/modules/gop/gop.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/gop/gop.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/gop/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
