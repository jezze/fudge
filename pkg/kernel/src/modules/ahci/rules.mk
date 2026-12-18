M:=\
    $(DIR_PKG)/kernel/src/modules/ahci/ahci.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ahci/ahci.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ahci/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
