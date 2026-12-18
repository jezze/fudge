DEMO_BIN:=\
    $(DIR_SRC)/demo/demo \

DEMO_CONFIG:=\
    $(DIR_SRC)/demo/mqs/demo.mqs \

$(DIR_BUILDPKG)/demo.tar.gz: $(DEMO_BIN) $(DEMO_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/demo
	@mkdir -p $(DIR_BUILDPKG)/demo/bin $(DIR_BUILDPKG)/demo/data/config
	@cp $(DEMO_BIN) $(DIR_BUILDPKG)/demo/bin
	@cp $(DEMO_CONFIG) $(DIR_BUILDPKG)/demo/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/demo .
