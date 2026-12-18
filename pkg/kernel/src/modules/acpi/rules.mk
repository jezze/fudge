M:=\
    $(DIR_PKG)/kernel/src/modules/acpi/acpi.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/acpi/acpi.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/acpi/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
