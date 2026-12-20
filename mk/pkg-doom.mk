DOOM_BIN:=\
    $(DIR_PKG)/doom/src/doom \

DOOM_MQ:=\
    $(DIR_PKG)/doom/mq/doom.mqs \

DOOM_ALFI:=\
    $(DIR_PKG)/doom/alfi/doom.alfi \

DOOM_WAD:=\
    $(DIR_PKG)/doom/wad/doom.wad \
    $(DIR_PKG)/doom/wad/prboom-plus.wad \

DOOM_MENU:=\
    $(DIR_PKG)/doom/menu/doom.mq \

PKG_doom:=$(call PKGFILES,bin,$(DOOM_BIN)) $(call PKGFILES,data/mq,$(DOOM_MQ)) $(call PKGFILES,data/doom/alfi,$(DOOM_ALFI)) $(call PKGFILES,data/doom/wad,$(DOOM_WAD)) $(call PKGFILES,data/menu,$(DOOM_MENU))

$(DIR_BUILDPKG)/doom.pkg: $(DOOM_BIN) $(DOOM_MQ) $(DOOM_ALFI) $(DOOM_WAD) $(DOOM_MENU)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/doom
	@mkdir -p $(DIR_BUILDPKG)/doom/bin $(DIR_BUILDPKG)/doom/data/mq $(DIR_BUILDPKG)/doom/data/doom/alfi $(DIR_BUILDPKG)/doom/data/doom/wad $(DIR_BUILDPKG)/doom/data/menu
	@cp $(DOOM_BIN) $(DIR_BUILDPKG)/doom/bin
	@cp $(DOOM_MQ) $(DIR_BUILDPKG)/doom/data/mq
	@cp $(DOOM_ALFI) $(DIR_BUILDPKG)/doom/data/doom/alfi
	@cp $(DOOM_WAD) $(DIR_BUILDPKG)/doom/data/doom/wad
	@cp $(DOOM_MENU) $(DIR_BUILDPKG)/doom/data/menu
	@tar -czf $@ -C $(DIR_BUILDPKG)/doom .
