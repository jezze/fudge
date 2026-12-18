WM_BIN:=\
    $(DIR_PKG)/wm/src/wm \

WM_MQ:=\
    $(DIR_PKG)/wm/schema/wm.mq \
    $(DIR_PKG)/wm/schema/wm.mqs \
    $(DIR_PKG)/wm/schema/wm-bindings.mq \
    $(DIR_PKG)/wm/schema/wm-filetypes.mq \
    $(DIR_PKG)/wm/schema/wm-theme-default.mq \
    $(DIR_PKG)/wm/schema/wm-bindings.mqs \
    $(DIR_PKG)/wm/schema/wm-filetypes.mqs \

WM_ALFI:=\
    $(DIR_PKG)/wm/alfi/wm.alfi \

WM_TOFFEE:=\
    $(DIR_PKG)/wm/toffee/arrow.tof \
    $(DIR_PKG)/wm/toffee/arrowdown.tof \
    $(DIR_PKG)/wm/toffee/arrowleft.tof \
    $(DIR_PKG)/wm/toffee/arrowright.tof \
    $(DIR_PKG)/wm/toffee/critical.tof \
    $(DIR_PKG)/wm/toffee/directory.tof \
    $(DIR_PKG)/wm/toffee/error.tof \
    $(DIR_PKG)/wm/toffee/file.tof \
    $(DIR_PKG)/wm/toffee/hamburger.tof \
    $(DIR_PKG)/wm/toffee/hand.tof \
    $(DIR_PKG)/wm/toffee/info.tof \
    $(DIR_PKG)/wm/toffee/maximize.tof \
    $(DIR_PKG)/wm/toffee/power.tof \
    $(DIR_PKG)/wm/toffee/settings.tof \
    $(DIR_PKG)/wm/toffee/text.tof \
    $(DIR_PKG)/wm/toffee/warning.tof \
    $(DIR_PKG)/wm/toffee/x.tof \

$(DIR_BUILDPKG)/wm.tar.gz: $(WM_BIN) $(WM_MQ) $(WM_ALFI) $(WM_TOFFEE)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wm
	@mkdir -p $(DIR_BUILDPKG)/wm/bin $(DIR_BUILDPKG)/wm/data/mq $(DIR_BUILDPKG)/wm/data/alfi $(DIR_BUILDPKG)/wm/data/toffee
	@cp $(WM_BIN) $(DIR_BUILDPKG)/wm/bin
	@cp $(WM_MQ) $(DIR_BUILDPKG)/wm/data/mq
	@cp $(WM_ALFI) $(DIR_BUILDPKG)/wm/data/alfi
	@cp $(WM_TOFFEE) $(DIR_BUILDPKG)/wm/data/toffee
	@tar -czf $@ -C $(DIR_BUILDPKG)/wm .
