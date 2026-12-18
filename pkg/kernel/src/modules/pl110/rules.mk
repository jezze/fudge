M:=\
    $(DIR_PKG)/kernel/src/modules/pl110/pl110.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/pl110/pl110.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/pl110/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
