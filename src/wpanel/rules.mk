B:=\
    $(DIR_SRC)/wpanel/wbutton \

O:=\
    $(DIR_SRC)/wpanel/wbutton.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/wpanel/wclock \

O:=\
    $(DIR_SRC)/wpanel/wclock.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk
