L:=\
    $(DIR_LIB)/fudge/fudge.a \

O:=\
    $(DIR_LIB)/fudge/base64.o \
    $(DIR_LIB)/fudge/buffer.o \
    $(DIR_LIB)/fudge/record.o \
    $(DIR_LIB)/fudge/cstring.o \
    $(DIR_LIB)/fudge/keys.o \
    $(DIR_LIB)/fudge/line.o \
    $(DIR_LIB)/fudge/list.o \
    $(DIR_LIB)/fudge/memory.o \
    $(DIR_LIB)/fudge/message.o \
    $(DIR_LIB)/fudge/mq.o \
    $(DIR_LIB)/fudge/mtwist.o \
    $(DIR_LIB)/fudge/regexp.o \
    $(DIR_LIB)/fudge/ring.o \
    $(DIR_LIB)/fudge/spinlock.o \
    $(DIR_LIB)/fudge/time.o \
    $(DIR_LIB)/fudge/url.o \
    $(DIR_LIB)/fudge/utf8.o \

$(DIR_LIB)/fudge/memory.o: CC_FLAGS:=$(CC_FLAGS) -fno-tree-loop-distribute-patterns

include $(DIR_LIB)/fudge/$(ARCH)/rules.mk
include $(DIR_MK)/lib.mk
