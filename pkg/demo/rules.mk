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

B:=\
    $(DIR_PKG)/demo/src/shaders \

O:=\
    $(DIR_PKG)/demo/src/shaders.o \
    $(DIR_PKG)/demo/src/virgl.o \
    $(DIR_PKG)/demo/src/i915.o \
    $(DIR_PKG)/demo/src/shader/seascape.o \
    $(DIR_PKG)/demo/src/shader/cubelines.o \
    $(DIR_PKG)/demo/src/shader/flame.o \
    $(DIR_PKG)/demo/src/shader/proteanclouds.o \
    $(DIR_PKG)/demo/src/shader/cineshader.o \
    $(DIR_PKG)/demo/src/shader/starnest.o \
    $(DIR_PKG)/demo/src/shader/basewarp.o \
    $(DIR_PKG)/demo/src/shader/waves.o \
    $(DIR_PKG)/demo/src/shader/tunnel.o \
    $(DIR_PKG)/demo/src/shader/julia.o \
    $(DIR_PKG)/demo/src/shader/clouds.o \
    $(DIR_PKG)/demo/src/shader/spheres.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

$(DIR_PKG)/demo/src/shaders.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS))

include $(DIR_MK)/bin.mk
