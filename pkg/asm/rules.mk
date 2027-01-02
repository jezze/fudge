B:=\
    $(DIR_PKG)/asm/src/asm \

O:=\
    $(DIR_PKG)/asm/src/aarch64.o \
    $(DIR_PKG)/asm/src/arm.o \
    $(DIR_PKG)/asm/src/asm.o \
    $(DIR_PKG)/asm/src/core.o \
    $(DIR_PKG)/asm/src/directive.o \
    $(DIR_PKG)/asm/src/elf.o \
    $(DIR_PKG)/asm/src/expr.o \
    $(DIR_PKG)/asm/src/input.o \
    $(DIR_PKG)/asm/src/line.o \
    $(DIR_PKG)/asm/src/literal.o \
    $(DIR_PKG)/asm/src/m68k.o \
    $(DIR_PKG)/asm/src/num.o \
    $(DIR_PKG)/asm/src/riscv.o \
    $(DIR_PKG)/asm/src/section.o \
    $(DIR_PKG)/asm/src/symbol.o \
    $(DIR_PKG)/asm/src/template.o \
    $(DIR_PKG)/asm/src/x86.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk
