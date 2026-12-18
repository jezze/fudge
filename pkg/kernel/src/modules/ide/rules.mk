M:=\
    $(DIR_PKG)/kernel/src/modules/ide/ide.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ide/ide.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ide/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
