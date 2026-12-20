GAMEBOY_BIN:=\
    $(DIR_PKG)/gameboy/src/gameboy \

GAMEBOY_MQ:=\
    $(DIR_PKG)/gameboy/mq/gameboy.mqs \

GAMEBOY_ALFI:=\
    $(DIR_PKG)/gameboy/alfi/gameboy.alfi \

GAMEBOY_ROM:=\
    $(DIR_PKG)/gameboy/rom/gejmboj.gb \
    $(DIR_PKG)/gameboy/rom/pocket.gb \

GAMEBOY_MENU:=\
    $(DIR_PKG)/gameboy/menu/gameboy.mq \

PKG_gameboy:=$(call PKGFILES,bin,$(GAMEBOY_BIN)) $(call PKGFILES,data/mq,$(GAMEBOY_MQ)) $(call PKGFILES,data/gameboy/alfi,$(GAMEBOY_ALFI)) $(call PKGFILES,data/gameboy/rom,$(GAMEBOY_ROM)) $(call PKGFILES,data/menu,$(GAMEBOY_MENU))

$(DIR_BUILDPKG)/gameboy.pkg: $(GAMEBOY_BIN) $(GAMEBOY_MQ) $(GAMEBOY_ALFI) $(GAMEBOY_ROM) $(GAMEBOY_MENU)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/gameboy
	@mkdir -p $(DIR_BUILDPKG)/gameboy/bin $(DIR_BUILDPKG)/gameboy/data/mq $(DIR_BUILDPKG)/gameboy/data/gameboy/alfi $(DIR_BUILDPKG)/gameboy/data/gameboy/rom $(DIR_BUILDPKG)/gameboy/data/menu
	@cp $(GAMEBOY_BIN) $(DIR_BUILDPKG)/gameboy/bin
	@cp $(GAMEBOY_MQ) $(DIR_BUILDPKG)/gameboy/data/mq
	@cp $(GAMEBOY_ALFI) $(DIR_BUILDPKG)/gameboy/data/gameboy/alfi
	@cp $(GAMEBOY_ROM) $(DIR_BUILDPKG)/gameboy/data/gameboy/rom
	@cp $(GAMEBOY_MENU) $(DIR_BUILDPKG)/gameboy/data/menu
	@tar -czf $@ -C $(DIR_BUILDPKG)/gameboy .
