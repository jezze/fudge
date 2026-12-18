M:=\
    $(DIR_PKG)/kernel/src/modules/hda/hda.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/hda/hda.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/hda/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
