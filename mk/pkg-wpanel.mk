WPANEL_BIN:=\
    $(DIR_SRC)/wpanel/walfi \
    $(DIR_SRC)/wpanel/wclock \
    $(DIR_SRC)/wpanel/wnotify \

WPANEL_CONFIG:=\
    $(DIR_SRC)/wpanel/mqs/walfi.mqs \
    $(DIR_SRC)/wpanel/mqs/wclock.mqs \
    $(DIR_SRC)/wpanel/mqs/wnotify.mqs \

$(DIR_BUILDPKG)/wpanel.tar.gz: $(WPANEL_BIN) $(WPANEL_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wpanel
	@mkdir -p $(DIR_BUILDPKG)/wpanel/bin $(DIR_BUILDPKG)/wpanel/data/config
	@cp $(WPANEL_BIN) $(DIR_BUILDPKG)/wpanel/bin
	@cp $(WPANEL_CONFIG) $(DIR_BUILDPKG)/wpanel/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/wpanel .
