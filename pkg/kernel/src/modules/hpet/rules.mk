M:=\
    $(DIR_PKG)/kernel/src/modules/hpet/hpet.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/hpet/hpet.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/hpet/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
