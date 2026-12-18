NES_BIN:=\
    $(DIR_SRC)/nes/nes \

NES_CONFIG:=\
    $(DIR_SRC)/nes/nes.mqs \

$(DIR_BUILDPKG)/nes.tar.gz: $(NES_BIN) $(NES_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/nes
	@mkdir -p $(DIR_BUILDPKG)/nes/bin $(DIR_BUILDPKG)/nes/data/config
	@cp $(NES_BIN) $(DIR_BUILDPKG)/nes/bin
	@cp $(NES_CONFIG) $(DIR_BUILDPKG)/nes/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/nes .
