B:=\
    $(DIR_SRC)/gameboy/gameboy \

O:=\
    $(DIR_SRC)/gameboy/audio.o \
    $(DIR_SRC)/gameboy/cpu.o \
    $(DIR_SRC)/gameboy/gameboy.o \
    $(DIR_SRC)/gameboy/video.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

ROOTPKG:=$(ROOTPKG) gameboy
