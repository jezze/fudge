B:=\
    $(DIR_SRC)/wpanel/walfi \

O:=\
    $(DIR_SRC)/wpanel/walfi.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/wpanel/wclock \

O:=\
    $(DIR_SRC)/wpanel/wclock.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/wpanel/wnotify \

O:=\
    $(DIR_SRC)/wpanel/wnotify.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
