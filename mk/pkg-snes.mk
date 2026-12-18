SNES_BIN:=\
    $(DIR_SRC)/snes/snes \

SNES_CONFIG:=\
    $(DIR_SRC)/snes/mqs/snes.mqs \

SNES_ALFI:=\
    $(DIR_SRC)/snes/alfi/snes.alfi \

$(DIR_BUILDPKG)/snes.tar.gz: $(SNES_BIN) $(SNES_CONFIG) $(SNES_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/snes
	@mkdir -p $(DIR_BUILDPKG)/snes/bin $(DIR_BUILDPKG)/snes/data/config $(DIR_BUILDPKG)/snes/data/alfi
	@cp $(SNES_BIN) $(DIR_BUILDPKG)/snes/bin
	@cp $(SNES_CONFIG) $(DIR_BUILDPKG)/snes/data/config
	@cp $(SNES_ALFI) $(DIR_BUILDPKG)/snes/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/snes .
