B:=\
    $(DIR_SRC)/utils/audiosrv \

O:=\
    $(DIR_SRC)/utils/audiosrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/configsrv \

O:=\
    $(DIR_SRC)/utils/configsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/automount \

O:=\
    $(DIR_SRC)/utils/automount.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/battery \

O:=\
    $(DIR_SRC)/utils/battery.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/cd \

O:=\
    $(DIR_SRC)/utils/cd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/fudge/fudge.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/complete \

O:=\
    $(DIR_SRC)/utils/complete.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/cp \

O:=\
    $(DIR_SRC)/utils/cp.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/crc \

O:=\
    $(DIR_SRC)/utils/crc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/date \

O:=\
    $(DIR_SRC)/utils/date.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/dhcpsrv \

O:=\
    $(DIR_SRC)/utils/dhcpsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/disk \

O:=\
    $(DIR_SRC)/utils/disk.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/dns \

O:=\
    $(DIR_SRC)/utils/dns.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/donut \

O:=\
    $(DIR_SRC)/utils/donut.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/dump \

O:=\
    $(DIR_SRC)/utils/dump.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/echo \

O:=\
    $(DIR_SRC)/utils/echo.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/elfload \

O:=\
    $(DIR_SRC)/utils/elfload.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/binary/binary.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/elfunload \

O:=\
    $(DIR_SRC)/utils/elfunload.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/binary/binary.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/cdfssrv \

O:=\
    $(DIR_SRC)/utils/cdfssrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/exit \

O:=\
    $(DIR_SRC)/utils/exit.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/ext2srv \

O:=\
    $(DIR_SRC)/utils/ext2srv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/fatsrv \

O:=\
    $(DIR_SRC)/utils/fatsrv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/grep \

O:=\
    $(DIR_SRC)/utils/grep.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/head \

O:=\
    $(DIR_SRC)/utils/head.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/mapimage \

O:=\
    $(DIR_SRC)/utils/mapimage.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/image/image.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/hello \

O:=\
    $(DIR_SRC)/utils/hello.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/help \

O:=\
    $(DIR_SRC)/utils/help.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/init \

O:=\
    $(DIR_SRC)/utils/init.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/irc \

O:=\
    $(DIR_SRC)/utils/irc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/kill \

O:=\
    $(DIR_SRC)/utils/kill.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/log \

O:=\
    $(DIR_SRC)/utils/log.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/ls \

O:=\
    $(DIR_SRC)/utils/ls.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/md5 \

O:=\
    $(DIR_SRC)/utils/md5.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/mq \

O:=\
    $(DIR_SRC)/utils/mq.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/motd \

O:=\
    $(DIR_SRC)/utils/motd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/mv \

O:=\
    $(DIR_SRC)/utils/mv.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/netcat \

O:=\
    $(DIR_SRC)/utils/netcat.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/netdump \

O:=\
    $(DIR_SRC)/utils/netdump.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/notify \

O:=\
    $(DIR_SRC)/utils/notify.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/play \

O:=\
    $(DIR_SRC)/utils/play.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/pwd \

O:=\
    $(DIR_SRC)/utils/pwd.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/random \

O:=\
    $(DIR_SRC)/utils/random.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/reboot \

O:=\
    $(DIR_SRC)/utils/reboot.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/respawn \

O:=\
    $(DIR_SRC)/utils/respawn.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/rm \

O:=\
    $(DIR_SRC)/utils/rm.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/services \

O:=\
    $(DIR_SRC)/utils/services.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/sha1 \

O:=\
    $(DIR_SRC)/utils/sha1.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/sh \

O:=\
    $(DIR_SRC)/utils/sh.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/shell \

O:=\
    $(DIR_SRC)/utils/shell.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/shutdown \

O:=\
    $(DIR_SRC)/utils/shutdown.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/socket \

O:=\
    $(DIR_SRC)/utils/socket.o \
    $(DIR_SRC)/utils/tls.o \

L:=\
    $(DIR_LIB)/ssl/ssl.a \
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

$(DIR_SRC)/utils/tls.o: PP_FLAGS:=$(filter-out -std=c89 -pedantic, $(PP_FLAGS)) $(SSL_FLAGS)
$(DIR_SRC)/utils/tls.o: CC_FLAGS:=$(filter-out -std=c89 -pedantic, $(CC_FLAGS)) -std=c99

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/sound \

O:=\
    $(DIR_SRC)/utils/sound.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/stat \

O:=\
    $(DIR_SRC)/utils/stat.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/tail \

O:=\
    $(DIR_SRC)/utils/tail.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/timestamp \

O:=\
    $(DIR_SRC)/utils/timestamp.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/touch \

O:=\
    $(DIR_SRC)/utils/touch.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/tr \

O:=\
    $(DIR_SRC)/utils/tr.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/untar \

O:=\
    $(DIR_SRC)/utils/untar.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/disk/disk.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/unzip \

O:=\
    $(DIR_SRC)/utils/unzip.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/compression/compression.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/vi \

O:=\
    $(DIR_SRC)/utils/vi.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/wc \

O:=\
    $(DIR_SRC)/utils/wc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/webc \

O:=\
    $(DIR_SRC)/utils/webc.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/webs \

O:=\
    $(DIR_SRC)/utils/webs.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \
    $(DIR_LIB)/socket/socket.a \
    $(DIR_LIB)/net/net.a \

include $(DIR_MK)/bin.mk

B:=\
    $(DIR_SRC)/utils/write \

O:=\
    $(DIR_SRC)/utils/write.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \
    $(DIR_LIB)/hash/hash.a \

include $(DIR_MK)/bin.mk
