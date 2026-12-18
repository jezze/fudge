M:=\
    $(DIR_PKG)/kernel/src/modules/pci/pci.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/pci/pci.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/pci/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
