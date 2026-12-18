POP_BIN:=\
    $(DIR_SRC)/pop/pop \

POP_CONFIG:=\
    $(DIR_SRC)/pop/pop.mqs \

$(DIR_BUILDPKG)/pop.tar.gz: $(POP_BIN) $(POP_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/pop
	@mkdir -p $(DIR_BUILDPKG)/pop/bin $(DIR_BUILDPKG)/pop/data/config
	@cp $(POP_BIN) $(DIR_BUILDPKG)/pop/bin
	@cp $(POP_CONFIG) $(DIR_BUILDPKG)/pop/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/pop .
