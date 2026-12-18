B:=\
    $(DIR_PKG)/snes/src/snes \

O:=\
    $(DIR_PKG)/snes/src/apu.o \
    $(DIR_PKG)/snes/src/cart.o \
    $(DIR_PKG)/snes/src/cpu.o \
    $(DIR_PKG)/snes/src/cx4.o \
    $(DIR_PKG)/snes/src/dma.o \
    $(DIR_PKG)/snes/src/dsp.o \
    $(DIR_PKG)/snes/src/input.o \
    $(DIR_PKG)/snes/src/main.o \
    $(DIR_PKG)/snes/src/port.o \
    $(DIR_PKG)/snes/src/ppu.o \
    $(DIR_PKG)/snes/src/snes.o \
    $(DIR_PKG)/snes/src/snes_other.o \
    $(DIR_PKG)/snes/src/spc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
