M:=\
    $(DIR_PKG)/kernel/src/modules/vga/vga.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/vga/vga.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/vga/main.o \
    $(DIR_PKG)/kernel/src/modules/vga/registers.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
