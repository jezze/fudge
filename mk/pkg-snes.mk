SNES_BIN:=\
    $(DIR_PKG)/snes/src/snes \

SNES_MQ:=\
    $(DIR_PKG)/snes/mq/snes.mqs \

SNES_ALFI:=\
    $(DIR_PKG)/snes/alfi/snes.alfi \

PKG_snes:=$(call PKGFILES,bin,$(SNES_BIN)) $(call PKGFILES,data/mq,$(SNES_MQ)) $(call PKGFILES,data/snes/alfi,$(SNES_ALFI))

$(DIR_BUILDPKG)/snes.pkg: $(SNES_BIN) $(SNES_MQ) $(SNES_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/snes
	@mkdir -p $(DIR_BUILDPKG)/snes/bin $(DIR_BUILDPKG)/snes/data/mq $(DIR_BUILDPKG)/snes/data/snes/alfi
	@cp $(SNES_BIN) $(DIR_BUILDPKG)/snes/bin
	@cp $(SNES_MQ) $(DIR_BUILDPKG)/snes/data/mq
	@cp $(SNES_ALFI) $(DIR_BUILDPKG)/snes/data/snes/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/snes .
