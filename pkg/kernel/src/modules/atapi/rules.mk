M:=\
    $(DIR_PKG)/kernel/src/modules/atapi/atapi.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/atapi/atapi.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/atapi/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
