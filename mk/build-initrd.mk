INITRD_PKG:=\
    $(DIR_BUILDPKG)/kernel.tar.gz \
    $(DIR_BUILDPKG)/utils.tar.gz \
    $(DIR_BUILDPKG)/volume-initrd.tar.gz \
    $(DIR_BUILDPKG)/wm.tar.gz \
    $(DIR_BUILDPKG)/wpanel.tar.gz \
    $(DIR_BUILDPKG)/wutils.tar.gz \

INITRD_BIN:=\
    $(UTILS_BIN) \
    $(WM_BIN) \
    $(WPANEL_BIN) \
    $(WUTILS_BIN) \

INITRD_MQ:=\
    $(KERNEL_MQ) \
    $(UTILS_MQ) \
    $(WM_MQ) \
    $(WPANEL_MQ) \
    $(WUTILS_MQ) \

INITRD_ALFI:=\
    $(WM_ALFI) \
    $(WPANEL_ALFI) \
    $(WUTILS_ALFI) \

INITRD_TOFFEE:=\
    $(WM_TOFFEE) \

ifneq ($(filter x86 x86_64,$(ARCH)),)
INITRD_PKG:=$(INITRD_PKG) $(DIR_BUILDPKG)/demo.tar.gz
INITRD_BIN:=$(INITRD_BIN) $(DEMO_BIN)
INITRD_MQ:=$(INITRD_MQ) $(DEMO_MQ)
endif
