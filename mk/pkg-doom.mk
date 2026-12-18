DOOM_BIN:=\
    $(DIR_PKG)/doom/src/doom \

DOOM_MQ:=\
    $(DIR_PKG)/doom/schema/doom.mqs \

DOOM_ALFI:=\
    $(DIR_PKG)/doom/alfi/doom.alfi \

$(DIR_BUILDPKG)/doom.tar.gz: $(DOOM_BIN) $(DOOM_MQ) $(DOOM_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/doom
	@mkdir -p $(DIR_BUILDPKG)/doom/bin $(DIR_BUILDPKG)/doom/data/mq $(DIR_BUILDPKG)/doom/data/alfi
	@cp $(DOOM_BIN) $(DIR_BUILDPKG)/doom/bin
	@cp $(DOOM_MQ) $(DIR_BUILDPKG)/doom/data/mq
	@cp $(DOOM_ALFI) $(DIR_BUILDPKG)/doom/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/doom .
