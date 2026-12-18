M:=\
    $(DIR_PKG)/kernel/src/modules/ata/ata.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ata/ata.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ata/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
