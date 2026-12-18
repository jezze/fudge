WM_BIN:=\
    $(DIR_SRC)/wm/wm \

WM_CONFIG:=\
    $(DIR_SRC)/wm/wm.mq \
    $(DIR_SRC)/wm/wm.mqs \
    $(DIR_SRC)/wm/wm-bindings.mq \
    $(DIR_SRC)/wm/wm-filetypes.mq \
    $(DIR_SRC)/wm/wm-theme-default.mq \
    $(DIR_SRC)/wm/wm-bindings.mqs \
    $(DIR_SRC)/wm/wm-filetypes.mqs \

WM_ALFI:=\
    $(DIR_SRC)/wm/wm.alfi \

$(DIR_BUILDPKG)/wm.tar.gz: $(WM_BIN) $(WM_CONFIG) $(WM_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wm
	@mkdir -p $(DIR_BUILDPKG)/wm/bin $(DIR_BUILDPKG)/wm/data/config $(DIR_BUILDPKG)/wm/data/alfi
	@cp $(WM_BIN) $(DIR_BUILDPKG)/wm/bin
	@cp $(WM_CONFIG) $(DIR_BUILDPKG)/wm/data/config
	@cp $(WM_ALFI) $(DIR_BUILDPKG)/wm/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wm .
