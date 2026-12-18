M:=\
    $(DIR_PKG)/kernel/src/modules/pic/pic.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/pic/pic.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/pic/main.o \
    $(DIR_PKG)/kernel/src/modules/pic/$(ARCH)/pic.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
