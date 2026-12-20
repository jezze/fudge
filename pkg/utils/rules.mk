B:=\
    $(DIR_PKG)/utils/src/ar \

O:=\
    $(DIR_PKG)/utils/src/ar.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/audiosrv \

O:=\
    $(DIR_PKG)/utils/src/audiosrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/configsrv \

O:=\
    $(DIR_PKG)/utils/src/configsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/automount \

O:=\
    $(DIR_PKG)/utils/src/automount.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/battery \

O:=\
    $(DIR_PKG)/utils/src/battery.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/build \

O:=\
    $(DIR_PKG)/utils/src/build.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/cd \

O:=\
    $(DIR_PKG)/utils/src/cd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/complete \

O:=\
    $(DIR_PKG)/utils/src/complete.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/cp \

O:=\
    $(DIR_PKG)/utils/src/cp.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/cpio \

O:=\
    $(DIR_PKG)/utils/src/cpio.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/crc \

O:=\
    $(DIR_PKG)/utils/src/crc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/date \

O:=\
    $(DIR_PKG)/utils/src/date.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/dhcpsrv \

O:=\
    $(DIR_PKG)/utils/src/dhcpsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/disk \

O:=\
    $(DIR_PKG)/utils/src/disk.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/dns \

O:=\
    $(DIR_PKG)/utils/src/dns.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/donut \

O:=\
    $(DIR_PKG)/utils/src/donut.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/dump \

O:=\
    $(DIR_PKG)/utils/src/dump.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/echo \

O:=\
    $(DIR_PKG)/utils/src/echo.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/elfload \

O:=\
    $(DIR_PKG)/utils/src/elfload.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/binary/binary.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/elflink \

O:=\
    $(DIR_PKG)/utils/src/elflink.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/elfunload \

O:=\
    $(DIR_PKG)/utils/src/elfunload.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/binary/binary.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/cdfssrv \

O:=\
    $(DIR_PKG)/utils/src/cdfssrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/exit \

O:=\
    $(DIR_PKG)/utils/src/exit.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/ext2srv \

O:=\
    $(DIR_PKG)/utils/src/ext2srv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/fatsrv \

O:=\
    $(DIR_PKG)/utils/src/fatsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/grep \

O:=\
    $(DIR_PKG)/utils/src/grep.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/head \

O:=\
    $(DIR_PKG)/utils/src/head.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/mapimage \

O:=\
    $(DIR_PKG)/utils/src/mapimage.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/image/image.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/hello \

O:=\
    $(DIR_PKG)/utils/src/hello.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/help \

O:=\
    $(DIR_PKG)/utils/src/help.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/init \

O:=\
    $(DIR_PKG)/utils/src/init.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/irc \

O:=\
    $(DIR_PKG)/utils/src/irc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/kill \

O:=\
    $(DIR_PKG)/utils/src/kill.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/log \

O:=\
    $(DIR_PKG)/utils/src/log.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/ls \

O:=\
    $(DIR_PKG)/utils/src/ls.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/md5 \

O:=\
    $(DIR_PKG)/utils/src/md5.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/mq \

O:=\
    $(DIR_PKG)/utils/src/mq.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/mkdir \

O:=\
    $(DIR_PKG)/utils/src/mkdir.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/motd \

O:=\
    $(DIR_PKG)/utils/src/motd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/mv \

O:=\
    $(DIR_PKG)/utils/src/mv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/netcat \

O:=\
    $(DIR_PKG)/utils/src/netcat.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/netdump \

O:=\
    $(DIR_PKG)/utils/src/netdump.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/notify \

O:=\
    $(DIR_PKG)/utils/src/notify.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/p9psrv \

O:=\
    $(DIR_PKG)/utils/src/p9psrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/play \

O:=\
    $(DIR_PKG)/utils/src/play.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/pkg \

O:=\
    $(DIR_PKG)/utils/src/pkg.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/plumb \

O:=\
    $(DIR_PKG)/utils/src/plumb.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/pwd \

O:=\
    $(DIR_PKG)/utils/src/pwd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/random \

O:=\
    $(DIR_PKG)/utils/src/random.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/reboot \

O:=\
    $(DIR_PKG)/utils/src/reboot.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/respawn \

O:=\
    $(DIR_PKG)/utils/src/respawn.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/rm \

O:=\
    $(DIR_PKG)/utils/src/rm.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/services \

O:=\
    $(DIR_PKG)/utils/src/services.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/sha1 \

O:=\
    $(DIR_PKG)/utils/src/sha1.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/sh \

O:=\
    $(DIR_PKG)/utils/src/sh.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/shell \

O:=\
    $(DIR_PKG)/utils/src/shell.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/shutdown \

O:=\
    $(DIR_PKG)/utils/src/shutdown.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/socket \

O:=\
    $(DIR_PKG)/utils/src/socket.o \
    $(DIR_PKG)/utils/src/tls.o \

L:=\
    $(DIR_LIB)/ssl/ssl.a \
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

$(DIR_PKG)/utils/src/tls.s: PP_FLAGS:=$(PP_FLAGS) $(SSL_FLAGS)

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/sound \

O:=\
    $(DIR_PKG)/utils/src/sound.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/stat \

O:=\
    $(DIR_PKG)/utils/src/stat.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/tail \

O:=\
    $(DIR_PKG)/utils/src/tail.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/tar \

O:=\
    $(DIR_PKG)/utils/src/tar.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/timestamp \

O:=\
    $(DIR_PKG)/utils/src/timestamp.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/touch \

O:=\
    $(DIR_PKG)/utils/src/touch.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/tr \

O:=\
    $(DIR_PKG)/utils/src/tr.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/vi \

O:=\
    $(DIR_PKG)/utils/src/vi.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/wc \

O:=\
    $(DIR_PKG)/utils/src/wc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/webc \

O:=\
    $(DIR_PKG)/utils/src/webc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/webs \

O:=\
    $(DIR_PKG)/utils/src/webs.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/write \

O:=\
    $(DIR_PKG)/utils/src/write.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_PKG)/utils/src/zip \

O:=\
    $(DIR_PKG)/utils/src/zip.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk
