B:=\
    $(DIR_SRC)/demo/demo \

O:=\
    $(DIR_SRC)/demo/demo.o \
    $(DIR_SRC)/demo/vector2.o \
    $(DIR_SRC)/demo/vector3.o \
    $(DIR_SRC)/demo/matrix3x3.o \
    $(DIR_SRC)/demo/scene/cube.o \
    $(DIR_SRC)/demo/scene/plasma.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/math/math.a \

$(DIR_SRC)/demo/demo.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_SRC)/demo/vector2.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_SRC)/demo/vector3.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_SRC)/demo/matrix3x3.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_SRC)/demo/scene/cube.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_SRC)/demo/scene/plasma.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))

include $(DIR_MK)/bin.mk
