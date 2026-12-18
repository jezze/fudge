M:=\
    $(DIR_PKG)/kernel/src/modules/apic/apic.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/apic/apic.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/apic/main.o \
    $(DIR_PKG)/kernel/src/modules/apic/$(ARCH)/apic.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
