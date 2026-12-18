B:=\
    $(DIR_PKG)/gameboy/src/gameboy \

O:=\
    $(DIR_PKG)/gameboy/src/audio.o \
    $(DIR_PKG)/gameboy/src/cpu.o \
    $(DIR_PKG)/gameboy/src/gameboy.o \
    $(DIR_PKG)/gameboy/src/video.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
