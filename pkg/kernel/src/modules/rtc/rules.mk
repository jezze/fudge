M:=\
    $(DIR_PKG)/kernel/src/modules/rtc/rtc.ko \

N:=\
    $(DIR_PKG)/kernel/src/modules/rtc/rtc.ko.map \

O:=\
    $(DIR_PKG)/kernel/src/modules/rtc/main.o \

L:=\
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/kmod.mk
