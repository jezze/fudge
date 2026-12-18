POP_BIN:=\
    $(DIR_SRC)/pop/pop \

POP_CONFIG:=\
    $(DIR_SRC)/pop/mqs/pop.mqs \

POP_ALFI:=\
    $(DIR_SRC)/pop/alfi/pop.alfi \

$(DIR_BUILDPKG)/pop.tar.gz: $(POP_BIN) $(POP_CONFIG) $(POP_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/pop
	@mkdir -p $(DIR_BUILDPKG)/pop/bin $(DIR_BUILDPKG)/pop/data/config $(DIR_BUILDPKG)/pop/data/alfi
	@cp $(POP_BIN) $(DIR_BUILDPKG)/pop/bin
	@cp $(POP_CONFIG) $(DIR_BUILDPKG)/pop/data/config
	@cp $(POP_ALFI) $(DIR_BUILDPKG)/pop/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/pop .
