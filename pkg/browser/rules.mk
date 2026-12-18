B:=\
    $(DIR_PKG)/browser/src/browser \

O:=\
    $(DIR_PKG)/browser/src/browser.o \
    $(DIR_PKG)/browser/src/css.o \
    $(DIR_PKG)/browser/src/date.o \
    $(DIR_PKG)/browser/src/font.o \
    $(DIR_PKG)/browser/src/html.o \
    $(DIR_PKG)/browser/src/js.o \
    $(DIR_PKG)/browser/src/layout.o \
    $(DIR_PKG)/browser/src/number.o \
    $(DIR_PKG)/browser/src/paint.o \
    $(DIR_PKG)/browser/src/svg.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/font/font.a \
    $(DIR_LIB)/image/image.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

$(DIR_PKG)/browser/src/css.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/browser/src/js.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/browser/src/number.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/browser/src/date.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/browser/src/svg.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))

include $(DIR_MK)/bin.mk
