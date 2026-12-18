M:=\
    $(DIR_PKG)/kernel/src/modules/io/x86_64/io.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/io/x86_64/io.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/io/x86_64/io.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
