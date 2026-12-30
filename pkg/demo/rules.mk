B:=\
    $(DIR_PKG)/demo/src/demo \

O:=\
    $(DIR_PKG)/demo/src/demo.o \
    $(DIR_PKG)/demo/src/vector2.o \
    $(DIR_PKG)/demo/src/vector3.o \
    $(DIR_PKG)/demo/src/matrix3x3.o \
    $(DIR_PKG)/demo/src/scene/cube.o \
    $(DIR_PKG)/demo/src/scene/plasma.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/math/math.a \

$(DIR_PKG)/demo/src/demo.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/vector2.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/vector3.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/matrix3x3.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/scene/cube.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/scene/plasma.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/demo/src/cube3d \

O:=\
    $(DIR_PKG)/demo/src/cube3d.o \
    $(DIR_PKG)/demo/src/virgl.o \
    $(DIR_PKG)/demo/src/i915.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/math/math.a \

$(DIR_PKG)/demo/src/cube3d.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/virgl.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))
$(DIR_PKG)/demo/src/i915.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))

include $(DIR_MK)/bin.mk
