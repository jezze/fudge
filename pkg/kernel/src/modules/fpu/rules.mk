M:=\
    $(DIR_PKG)/kernel/src/modules/fpu/fpu.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/fpu/fpu.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/fpu/main.o \
    $(DIR_PKG)/kernel/src/modules/fpu/fpu.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
