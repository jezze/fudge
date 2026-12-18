WM_BIN:=\
    $(DIR_SRC)/wm/wm \

WM_CONFIG:=\
    $(DIR_SRC)/wm/mqs/wm.mq \
    $(DIR_SRC)/wm/mqs/wm.mqs \
    $(DIR_SRC)/wm/mqs/wm-bindings.mq \
    $(DIR_SRC)/wm/mqs/wm-filetypes.mq \
    $(DIR_SRC)/wm/mqs/wm-theme-default.mq \
    $(DIR_SRC)/wm/mqs/wm-bindings.mqs \
    $(DIR_SRC)/wm/mqs/wm-filetypes.mqs \

WM_ALFI:=\
    $(DIR_SRC)/wm/alfi/wm.alfi \

WM_TOFFEE:=\
    $(DIR_SRC)/wm/toffee/arrow.tof \
    $(DIR_SRC)/wm/toffee/arrowdown.tof \
    $(DIR_SRC)/wm/toffee/arrowleft.tof \
    $(DIR_SRC)/wm/toffee/arrowright.tof \
    $(DIR_SRC)/wm/toffee/critical.tof \
    $(DIR_SRC)/wm/toffee/directory.tof \
    $(DIR_SRC)/wm/toffee/error.tof \
    $(DIR_SRC)/wm/toffee/file.tof \
    $(DIR_SRC)/wm/toffee/hamburger.tof \
    $(DIR_SRC)/wm/toffee/hand.tof \
    $(DIR_SRC)/wm/toffee/info.tof \
    $(DIR_SRC)/wm/toffee/maximize.tof \
    $(DIR_SRC)/wm/toffee/power.tof \
    $(DIR_SRC)/wm/toffee/settings.tof \
    $(DIR_SRC)/wm/toffee/text.tof \
    $(DIR_SRC)/wm/toffee/warning.tof \
    $(DIR_SRC)/wm/toffee/x.tof \

$(DIR_BUILDPKG)/wm.tar.gz: $(WM_BIN) $(WM_CONFIG) $(WM_ALFI) $(WM_TOFFEE)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wm
	@mkdir -p $(DIR_BUILDPKG)/wm/bin $(DIR_BUILDPKG)/wm/data/config $(DIR_BUILDPKG)/wm/data/alfi $(DIR_BUILDPKG)/wm/data/toffee
	@cp $(WM_BIN) $(DIR_BUILDPKG)/wm/bin
	@cp $(WM_CONFIG) $(DIR_BUILDPKG)/wm/data/config
	@cp $(WM_ALFI) $(DIR_BUILDPKG)/wm/data/alfi
	@cp $(WM_TOFFEE) $(DIR_BUILDPKG)/wm/data/toffee
	@tar -czf $@ -C $(DIR_BUILDPKG)/wm .
