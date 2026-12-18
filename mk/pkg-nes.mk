NES_BIN:=\
    $(DIR_SRC)/nes/nes \

NES_CONFIG:=\
    $(DIR_SRC)/nes/mqs/nes.mqs \

NES_ALFI:=\
    $(DIR_SRC)/nes/alfi/nes.alfi \

$(DIR_BUILDPKG)/nes.tar.gz: $(NES_BIN) $(NES_CONFIG) $(NES_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/nes
	@mkdir -p $(DIR_BUILDPKG)/nes/bin $(DIR_BUILDPKG)/nes/data/config $(DIR_BUILDPKG)/nes/data/alfi
	@cp $(NES_BIN) $(DIR_BUILDPKG)/nes/bin
	@cp $(NES_CONFIG) $(DIR_BUILDPKG)/nes/data/config
	@cp $(NES_ALFI) $(DIR_BUILDPKG)/nes/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/nes .
