M:=\
    $(DIR_PKG)/kernel/src/modules/msr/x86_64/msr.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/msr/x86_64/msr.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/msr/main.o \
    $(DIR_PKG)/kernel/src/modules/msr/x86_64/msr.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
