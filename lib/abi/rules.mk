L:=\
    $(DIR_LIB)/abi/abi.a \

O:=\
    $(DIR_LIB)/abi/channel.o \
    $(DIR_LIB)/abi/config.o \
    $(DIR_LIB)/abi/crt0.o \
    $(DIR_LIB)/abi/fs.o \
    $(DIR_LIB)/abi/job.o \
    $(DIR_LIB)/abi/option.o \
    $(DIR_LIB)/abi/page.o \
    $(DIR_LIB)/abi/system.o \

include $(DIR_LIB)/abi/$(ARCH)/rules.mk
include $(DIR_MK)/lib.mk
