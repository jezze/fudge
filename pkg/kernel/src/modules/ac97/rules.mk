M:=\
    $(DIR_PKG)/kernel/src/modules/ac97/ac97.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/ac97/ac97.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/ac97/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
