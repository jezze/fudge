GAMEBOY_BIN:=\
    $(DIR_SRC)/gameboy/gameboy \

GAMEBOY_CONFIG:=\
    $(DIR_SRC)/gameboy/mqs/gameboy.mqs \

GAMEBOY_ALFI:=\
    $(DIR_SRC)/gameboy/alfi/gameboy.alfi \

$(DIR_BUILDPKG)/gameboy.tar.gz: $(GAMEBOY_BIN) $(GAMEBOY_CONFIG) $(GAMEBOY_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/gameboy
	@mkdir -p $(DIR_BUILDPKG)/gameboy/bin $(DIR_BUILDPKG)/gameboy/data/config $(DIR_BUILDPKG)/gameboy/data/alfi
	@cp $(GAMEBOY_BIN) $(DIR_BUILDPKG)/gameboy/bin
	@cp $(GAMEBOY_CONFIG) $(DIR_BUILDPKG)/gameboy/data/config
	@cp $(GAMEBOY_ALFI) $(DIR_BUILDPKG)/gameboy/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/gameboy .
