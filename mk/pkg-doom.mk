DOOM_BIN:=\
    $(DIR_PKG)/doom/src/doom \

DOOM_MQ:=\
    $(DIR_PKG)/doom/mq/doom.mqs \

DOOM_ALFI:=\
    $(DIR_PKG)/doom/alfi/doom.alfi \

DOOM_WAD:=\
    $(DIR_PKG)/doom/wad/doom.wad \
    $(DIR_PKG)/doom/wad/prboom-plus.wad \

$(DIR_BUILDPKG)/doom.tar.gz: $(DOOM_BIN) $(DOOM_MQ) $(DOOM_ALFI) $(DOOM_WAD)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/doom
	@mkdir -p $(DIR_BUILDPKG)/doom/bin $(DIR_BUILDPKG)/doom/data/mq $(DIR_BUILDPKG)/doom/data/doom/alfi $(DIR_BUILDPKG)/doom/data/doom/wad
	@cp $(DOOM_BIN) $(DIR_BUILDPKG)/doom/bin
	@cp $(DOOM_MQ) $(DIR_BUILDPKG)/doom/data/mq
	@cp $(DOOM_ALFI) $(DIR_BUILDPKG)/doom/data/doom/alfi
	@cp $(DOOM_WAD) $(DIR_BUILDPKG)/doom/data/doom/wad
	@tar -czf $@ -C $(DIR_BUILDPKG)/doom .
