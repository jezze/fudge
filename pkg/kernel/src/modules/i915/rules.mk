M:=\
    $(DIR_PKG)/kernel/src/modules/i915/i915.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/i915/i915.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/i915/main.o \
    $(DIR_PKG)/kernel/src/modules/i915/render.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
