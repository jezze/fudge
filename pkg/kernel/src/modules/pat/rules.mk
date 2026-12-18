M:=\
    $(DIR_PKG)/kernel/src/modules/pat/pat.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/pat/pat.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/pat/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
