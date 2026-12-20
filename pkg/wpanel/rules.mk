B:=\
    $(DIR_PKG)/wpanel/src/walfi \

O:=\
    $(DIR_PKG)/wpanel/src/walfi.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/wpanel/src/wclock \

O:=\
    $(DIR_PKG)/wpanel/src/wclock.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/wpanel/src/wmenu \

O:=\
    $(DIR_PKG)/wpanel/src/wmenu.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/wpanel/src/wnotify \

O:=\
    $(DIR_PKG)/wpanel/src/wnotify.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
