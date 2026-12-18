B:=\
    $(DIR_PKG)/pop/src/pop \

O:=\
    $(DIR_PKG)/pop/src/data.o \
    $(DIR_PKG)/pop/src/midi.o \
    $(DIR_PKG)/pop/src/opl3.o \
    $(DIR_PKG)/pop/src/options.o \
    $(DIR_PKG)/pop/src/pop.o \
    $(DIR_PKG)/pop/src/port.o \
    $(DIR_PKG)/pop/src/sdl.o \
    $(DIR_PKG)/pop/src/seg000.o \
    $(DIR_PKG)/pop/src/seg001.o \
    $(DIR_PKG)/pop/src/seg002.o \
    $(DIR_PKG)/pop/src/seg003.o \
    $(DIR_PKG)/pop/src/seg004.o \
    $(DIR_PKG)/pop/src/seg005.o \
    $(DIR_PKG)/pop/src/seg006.o \
    $(DIR_PKG)/pop/src/seg007.o \
    $(DIR_PKG)/pop/src/seg008.o \
    $(DIR_PKG)/pop/src/seg009.o \
    $(DIR_PKG)/pop/src/seqtbl.o \
    $(DIR_PKG)/pop/src/$(ARCH)/setjmp.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/image/image.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
