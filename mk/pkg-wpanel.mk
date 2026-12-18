WPANEL_BIN:=\
    $(DIR_SRC)/wpanel/walfi \
    $(DIR_SRC)/wpanel/wclock \
    $(DIR_SRC)/wpanel/wnotify \

WPANEL_MQ:=\
    $(DIR_SRC)/wpanel/schema/walfi.mqs \
    $(DIR_SRC)/wpanel/schema/wclock.mqs \
    $(DIR_SRC)/wpanel/schema/wnotify.mqs \

$(DIR_BUILDPKG)/wpanel.tar.gz: $(WPANEL_BIN) $(WPANEL_MQ)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wpanel
	@mkdir -p $(DIR_BUILDPKG)/wpanel/bin $(DIR_BUILDPKG)/wpanel/data/mq
	@cp $(WPANEL_BIN) $(DIR_BUILDPKG)/wpanel/bin
	@cp $(WPANEL_MQ) $(DIR_BUILDPKG)/wpanel/data/mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/wpanel .
