B:=\
    $(DIR_PKG)/srv/src/audiosrv \

O:=\
    $(DIR_PKG)/srv/src/audiosrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/cdfssrv \

O:=\
    $(DIR_PKG)/srv/src/cdfssrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/configsrv \

O:=\
    $(DIR_PKG)/srv/src/configsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/dhcpsrv \

O:=\
    $(DIR_PKG)/srv/src/dhcpsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/ext2srv \

O:=\
    $(DIR_PKG)/srv/src/ext2srv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/fatsrv \

O:=\
    $(DIR_PKG)/srv/src/fatsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/mountsrv \

O:=\
    $(DIR_PKG)/srv/src/mountsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/srv/src/p9psrv \

O:=\
    $(DIR_PKG)/srv/src/p9psrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk
