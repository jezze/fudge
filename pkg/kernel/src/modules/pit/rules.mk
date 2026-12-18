M:=\
    $(DIR_PKG)/kernel/src/modules/pit/pit.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/pit/pit.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/pit/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
