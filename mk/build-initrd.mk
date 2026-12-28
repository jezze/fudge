INITRD_PKG:=\
    $(DIR_BUILDPKG)/kernel.pkg \
    $(DIR_BUILDPKG)/srv.pkg \
    $(DIR_BUILDPKG)/utils.pkg \
    $(DIR_BUILDPKG)/volume-initrd.pkg \
    $(DIR_BUILDPKG)/wm.pkg \
    $(DIR_BUILDPKG)/wpanel.pkg \
    $(DIR_BUILDPKG)/wutils.pkg \

INITRD_BIN:=\
    $(SRV_BIN) \
    $(UTILS_BIN) \
    $(WM_BIN) \
    $(WPANEL_BIN) \
    $(WUTILS_BIN) \

INITRD_MQ:=\
    $(KERNEL_MQ) \
    $(SRV_MQ) \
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
INITRD_PKG:=$(INITRD_PKG) $(DIR_BUILDPKG)/demo.pkg
INITRD_BIN:=$(INITRD_BIN) $(DEMO_BIN)
INITRD_MQ:=$(INITRD_MQ) $(DEMO_MQ)
endif
