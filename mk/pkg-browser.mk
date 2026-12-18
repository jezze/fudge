BROWSER_BIN:=\
    $(DIR_SRC)/browser/browser \

BROWSER_CONFIG:=\
    $(DIR_SRC)/browser/browser.mqs \

$(DIR_BUILDPKG)/browser.tar.gz: $(BROWSER_BIN) $(BROWSER_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/browser
	@mkdir -p $(DIR_BUILDPKG)/browser/bin $(DIR_BUILDPKG)/browser/data/config
	@cp $(BROWSER_BIN) $(DIR_BUILDPKG)/browser/bin
	@cp $(BROWSER_CONFIG) $(DIR_BUILDPKG)/browser/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/browser .
