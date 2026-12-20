NES_BIN:=\
    $(DIR_PKG)/nes/src/nes \

NES_MQ:=\
    $(DIR_PKG)/nes/mq/nes.mqs \

NES_ALFI:=\
    $(DIR_PKG)/nes/alfi/nes.alfi \

NES_ROM:=\
    $(DIR_PKG)/nes/rom/wolfling14.nes \

NES_MENU:=\
    $(DIR_PKG)/nes/menu/nes.mq \

PKG_nes:=$(call PKGFILES,bin,$(NES_BIN)) $(call PKGFILES,data/mq,$(NES_MQ)) $(call PKGFILES,data/nes/alfi,$(NES_ALFI)) $(call PKGFILES,data/nes/rom,$(NES_ROM)) $(call PKGFILES,data/menu,$(NES_MENU))

$(DIR_BUILDPKG)/nes.pkg: $(NES_BIN) $(NES_MQ) $(NES_ALFI) $(NES_ROM) $(NES_MENU)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/nes
	@mkdir -p $(DIR_BUILDPKG)/nes/bin $(DIR_BUILDPKG)/nes/data/mq $(DIR_BUILDPKG)/nes/data/nes/alfi $(DIR_BUILDPKG)/nes/data/nes/rom $(DIR_BUILDPKG)/nes/data/menu
	@cp $(NES_BIN) $(DIR_BUILDPKG)/nes/bin
	@cp $(NES_MQ) $(DIR_BUILDPKG)/nes/data/mq
	@cp $(NES_ALFI) $(DIR_BUILDPKG)/nes/data/nes/alfi
	@cp $(NES_ROM) $(DIR_BUILDPKG)/nes/data/nes/rom
	@cp $(NES_MENU) $(DIR_BUILDPKG)/nes/data/menu
	@tar -czf $@ -C $(DIR_BUILDPKG)/nes .
