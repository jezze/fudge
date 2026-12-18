M:=\
    $(DIR_PKG)/kernel/src/modules/nvme/nvme.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/nvme/nvme.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/nvme/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
