M:=\
    $(DIR_PKG)/kernel/src/modules/sse/sse.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/sse/sse.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/sse/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
