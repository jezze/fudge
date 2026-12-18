GAMEBOY_BIN:=\
    $(DIR_PKG)/gameboy/src/gameboy \

GAMEBOY_MQ:=\
    $(DIR_PKG)/gameboy/schema/gameboy.mqs \

GAMEBOY_ALFI:=\
    $(DIR_PKG)/gameboy/alfi/gameboy.alfi \

$(DIR_BUILDPKG)/gameboy.tar.gz: $(GAMEBOY_BIN) $(GAMEBOY_MQ) $(GAMEBOY_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/gameboy
	@mkdir -p $(DIR_BUILDPKG)/gameboy/bin $(DIR_BUILDPKG)/gameboy/data/mq $(DIR_BUILDPKG)/gameboy/data/alfi
	@cp $(GAMEBOY_BIN) $(DIR_BUILDPKG)/gameboy/bin
	@cp $(GAMEBOY_MQ) $(DIR_BUILDPKG)/gameboy/data/mq
	@cp $(GAMEBOY_ALFI) $(DIR_BUILDPKG)/gameboy/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/gameboy .
