B:=\
    $(DIR_PKG)/nes/src/nes \

O:=\
    $(DIR_PKG)/nes/src/apu.o \
    $(DIR_PKG)/nes/src/axrom.o \
    $(DIR_PKG)/nes/src/cnrom.o \
    $(DIR_PKG)/nes/src/colordreams.o \
    $(DIR_PKG)/nes/src/controller.o \
    $(DIR_PKG)/nes/src/cprom.o \
    $(DIR_PKG)/nes/src/cpu6502.o \
    $(DIR_PKG)/nes/src/emulator.o \
    $(DIR_PKG)/nes/src/gnrom.o \
    $(DIR_PKG)/nes/src/mapper.o \
    $(DIR_PKG)/nes/src/mapper185.o \
    $(DIR_PKG)/nes/src/mixer.o \
    $(DIR_PKG)/nes/src/mmc1.o \
    $(DIR_PKG)/nes/src/mmc3.o \
    $(DIR_PKG)/nes/src/mmu.o \
    $(DIR_PKG)/nes/src/nes.o \
    $(DIR_PKG)/nes/src/port.o \
    $(DIR_PKG)/nes/src/ppu.o \
    $(DIR_PKG)/nes/src/utils.o \
    $(DIR_PKG)/nes/src/uxrom.o \
    $(DIR_PKG)/nes/src/vrc1.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
