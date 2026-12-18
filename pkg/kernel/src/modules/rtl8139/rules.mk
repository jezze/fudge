M:=\
    $(DIR_PKG)/kernel/src/modules/rtl8139/rtl8139.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/rtl8139/rtl8139.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/rtl8139/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/kmod.mk
