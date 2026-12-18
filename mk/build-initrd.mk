INITRD_PKG:=\
    $(DIR_BUILDPKG)/kernel.tar.gz \
    $(DIR_BUILDPKG)/utils.tar.gz \
    $(DIR_BUILDPKG)/wm.tar.gz \
    $(DIR_BUILDPKG)/wpanel.tar.gz \
    $(DIR_BUILDPKG)/wutils.tar.gz \

INITRD_BIN:=\
    $(UTILS_BIN) \
    $(WM_BIN) \
    $(WPANEL_BIN) \
    $(WUTILS_BIN) \

INITRD_CONFIG:=\
    $(UTILS_CONFIG) \
    $(WM_CONFIG) \
    $(WPANEL_CONFIG) \
    $(WUTILS_CONFIG) \

INITRD_ALFI:=\
    $(WM_ALFI) \
    $(WUTILS_ALFI) \

INITRD_TOFFEE:=\
    $(WM_TOFFEE) \

ifneq ($(filter x86 x86_64,$(ARCH)),)
INITRD_PKG:=$(INITRD_PKG) $(DIR_BUILDPKG)/demo.tar.gz
INITRD_BIN:=$(INITRD_BIN) $(DEMO_BIN)
INITRD_CONFIG:=$(INITRD_CONFIG) $(DEMO_CONFIG)
endif
