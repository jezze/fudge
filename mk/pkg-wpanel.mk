WPANEL_BIN:=\
    $(DIR_PKG)/wpanel/src/walfi \
    $(DIR_PKG)/wpanel/src/wclock \
    $(DIR_PKG)/wpanel/src/wmenu \
    $(DIR_PKG)/wpanel/src/wnotify \

WPANEL_MQ:=\
    $(DIR_PKG)/wpanel/mq/walfi.mqs \
    $(DIR_PKG)/wpanel/mq/wclock.mqs \
    $(DIR_PKG)/wpanel/mq/wmenu.mqs \
    $(DIR_PKG)/wpanel/mq/wnotify.mqs \

WPANEL_ALFI:=\
    $(DIR_PKG)/wpanel/alfi/panel.alfi \
    $(DIR_PKG)/wpanel/alfi/quit.alfi \

PKG_wpanel:=$(call PKGFILES,bin,$(WPANEL_BIN)) $(call PKGFILES,data/mq,$(WPANEL_MQ)) $(call PKGFILES,data/wpanel/alfi,$(WPANEL_ALFI))

$(DIR_BUILDPKG)/wpanel.pkg: $(WPANEL_BIN) $(WPANEL_MQ) $(WPANEL_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wpanel
	@mkdir -p $(DIR_BUILDPKG)/wpanel/bin $(DIR_BUILDPKG)/wpanel/data/mq $(DIR_BUILDPKG)/wpanel/data/wpanel/alfi
	@cp $(WPANEL_BIN) $(DIR_BUILDPKG)/wpanel/bin
	@cp $(WPANEL_MQ) $(DIR_BUILDPKG)/wpanel/data/mq
	@cp $(WPANEL_ALFI) $(DIR_BUILDPKG)/wpanel/data/wpanel/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wpanel .
