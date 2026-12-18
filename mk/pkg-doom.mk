DOOM_BIN:=\
    $(DIR_PKG)/doom/src/doom \

DOOM_MQ:=\
    $(DIR_PKG)/doom/mq/doom.mqs \

DOOM_ALFI:=\
    $(DIR_PKG)/doom/alfi/doom.alfi \

DOOM_DATA:=\
    $(DIR_PKG)/doom/data/doom.wad \
    $(DIR_PKG)/doom/data/prboom-plus.wad \

$(DIR_BUILDPKG)/doom.tar.gz: $(DOOM_BIN) $(DOOM_MQ) $(DOOM_ALFI) $(DOOM_DATA)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/doom
	@mkdir -p $(DIR_BUILDPKG)/doom/bin $(DIR_BUILDPKG)/doom/data/mq $(DIR_BUILDPKG)/doom/data/alfi $(DIR_BUILDPKG)/doom/data/doom
	@cp $(DOOM_BIN) $(DIR_BUILDPKG)/doom/bin
	@cp $(DOOM_MQ) $(DIR_BUILDPKG)/doom/data/mq
	@cp $(DOOM_ALFI) $(DIR_BUILDPKG)/doom/data/alfi
	@cp $(DOOM_DATA) $(DIR_BUILDPKG)/doom/data/doom
	@tar -czf $@ -C $(DIR_BUILDPKG)/doom .
