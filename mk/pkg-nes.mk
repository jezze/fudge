NES_BIN:=\
    $(DIR_PKG)/nes/src/nes \

NES_MQ:=\
    $(DIR_PKG)/nes/schema/nes.mqs \

NES_ALFI:=\
    $(DIR_PKG)/nes/alfi/nes.alfi \

$(DIR_BUILDPKG)/nes.tar.gz: $(NES_BIN) $(NES_MQ) $(NES_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/nes
	@mkdir -p $(DIR_BUILDPKG)/nes/bin $(DIR_BUILDPKG)/nes/data/mq $(DIR_BUILDPKG)/nes/data/alfi
	@cp $(NES_BIN) $(DIR_BUILDPKG)/nes/bin
	@cp $(NES_MQ) $(DIR_BUILDPKG)/nes/data/mq
	@cp $(NES_ALFI) $(DIR_BUILDPKG)/nes/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/nes .
