B:=\
    $(DIR_SRC)/asm/asm \

O:=\
    $(DIR_SRC)/asm/asm.o \
    $(DIR_SRC)/asm/core.o \
    $(DIR_SRC)/asm/directive.o \
    $(DIR_SRC)/asm/elf.o \
    $(DIR_SRC)/asm/expr.o \
    $(DIR_SRC)/asm/input.o \
    $(DIR_SRC)/asm/line.o \
    $(DIR_SRC)/asm/num.o \
    $(DIR_SRC)/asm/section.o \
    $(DIR_SRC)/asm/symbol.o \
    $(DIR_SRC)/asm/x86.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

ROOTBIN:=$(ROOTBIN) $(B)
