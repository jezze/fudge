GAMEBOY_BIN:=\
    $(DIR_SRC)/gameboy/gameboy \

GAMEBOY_CONFIG:=\
    $(DIR_SRC)/gameboy/gameboy.mqs \

$(DIR_BUILDPKG)/gameboy.tar.gz: $(GAMEBOY_BIN) $(GAMEBOY_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/gameboy
	@mkdir -p $(DIR_BUILDPKG)/gameboy/bin $(DIR_BUILDPKG)/gameboy/data/config
	@cp $(GAMEBOY_BIN) $(DIR_BUILDPKG)/gameboy/bin
	@cp $(GAMEBOY_CONFIG) $(DIR_BUILDPKG)/gameboy/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/gameboy .
