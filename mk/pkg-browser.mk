BROWSER_BIN:=\
    $(DIR_SRC)/browser/browser \

BROWSER_CONFIG:=\
    $(DIR_SRC)/browser/mqs/browser.mqs \

BROWSER_ALFI:=\
    $(DIR_SRC)/browser/alfi/browser.alfi \

$(DIR_BUILDPKG)/browser.tar.gz: $(BROWSER_BIN) $(BROWSER_CONFIG) $(BROWSER_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/browser
	@mkdir -p $(DIR_BUILDPKG)/browser/bin $(DIR_BUILDPKG)/browser/data/config $(DIR_BUILDPKG)/browser/data/alfi
	@cp $(BROWSER_BIN) $(DIR_BUILDPKG)/browser/bin
	@cp $(BROWSER_CONFIG) $(DIR_BUILDPKG)/browser/data/config
	@cp $(BROWSER_ALFI) $(DIR_BUILDPKG)/browser/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/browser .
