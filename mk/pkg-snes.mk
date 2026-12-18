SNES_BIN:=\
    $(DIR_SRC)/snes/snes \

SNES_CONFIG:=\
    $(DIR_SRC)/snes/snes.mqs \

$(DIR_BUILDPKG)/snes.tar.gz: $(SNES_BIN) $(SNES_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/snes
	@mkdir -p $(DIR_BUILDPKG)/snes/bin $(DIR_BUILDPKG)/snes/data/config
	@cp $(SNES_BIN) $(DIR_BUILDPKG)/snes/bin
	@cp $(SNES_CONFIG) $(DIR_BUILDPKG)/snes/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/snes .
