B:=\
    $(DIR_PKG)/wm/src/wm \

O:=\
    $(DIR_PKG)/wm/src/attr.o \
    $(DIR_PKG)/wm/src/bind.o \
    $(DIR_PKG)/wm/src/blit.o \
    $(DIR_PKG)/wm/src/cmap.o \
    $(DIR_PKG)/wm/src/parser.o \
    $(DIR_PKG)/wm/src/pool.o \
    $(DIR_PKG)/wm/src/record.o \
    $(DIR_PKG)/wm/src/render.o \
    $(DIR_PKG)/wm/src/strpool.o \
    $(DIR_PKG)/wm/src/text.o \
    $(DIR_PKG)/wm/src/util.o \
    $(DIR_PKG)/wm/src/widget.o \
    $(DIR_PKG)/wm/src/wm.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/font/font.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk
