B:=\
    $(DIR_SRC)/snes/snes \

O:=\
    $(DIR_SRC)/snes/apu.o \
    $(DIR_SRC)/snes/cart.o \
    $(DIR_SRC)/snes/cpu.o \
    $(DIR_SRC)/snes/cx4.o \
    $(DIR_SRC)/snes/dma.o \
    $(DIR_SRC)/snes/dsp.o \
    $(DIR_SRC)/snes/input.o \
    $(DIR_SRC)/snes/main.o \
    $(DIR_SRC)/snes/port.o \
    $(DIR_SRC)/snes/ppu.o \
    $(DIR_SRC)/snes/snes.o \
    $(DIR_SRC)/snes/snes_other.o \
    $(DIR_SRC)/snes/spc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

ROOTBIN:=$(ROOTBIN) $(B)
