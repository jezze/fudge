DOOM_BIN:=\
    $(DIR_SRC)/doom/doom \

DOOM_CONFIG:=\
    $(DIR_SRC)/doom/mqs/doom.mqs \

DOOM_ALFI:=\
    $(DIR_SRC)/doom/alfi/doom.alfi \

$(DIR_BUILDPKG)/doom.tar.gz: $(DOOM_BIN) $(DOOM_CONFIG) $(DOOM_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/doom
	@mkdir -p $(DIR_BUILDPKG)/doom/bin $(DIR_BUILDPKG)/doom/data/config $(DIR_BUILDPKG)/doom/data/alfi
	@cp $(DOOM_BIN) $(DIR_BUILDPKG)/doom/bin
	@cp $(DOOM_CONFIG) $(DIR_BUILDPKG)/doom/data/config
	@cp $(DOOM_ALFI) $(DIR_BUILDPKG)/doom/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/doom .
