M:=\
    $(DIR_PKG)/kernel/src/modules/cpuid/x86_64/cpuid.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/cpuid/x86_64/cpuid.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/cpuid/main.o \
    $(DIR_PKG)/kernel/src/modules/cpuid/x86_64/cpuid.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
