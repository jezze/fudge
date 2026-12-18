M:=\
    $(DIR_PKG)/kernel/src/modules/ramfb/ramfb.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ramfb/ramfb.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ramfb/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
