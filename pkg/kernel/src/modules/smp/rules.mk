M:=\
    $(DIR_PKG)/kernel/src/modules/smp/smp.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/smp/smp.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/smp/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_PKG)/kernel/src/modules/smp/$(ARCH)/rules.mk
include $(DIR_MK)/kmod.mk
