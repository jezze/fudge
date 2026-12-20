BROWSER_BIN:=\
    $(DIR_PKG)/browser/src/browser \

BROWSER_MQ:=\
    $(DIR_PKG)/browser/mq/browser.mqs \

BROWSER_ALFI:=\
    $(DIR_PKG)/browser/alfi/browser.alfi \

BROWSER_MENU:=\
    $(DIR_PKG)/browser/menu/browser.mq \

PKG_browser:=$(call PKGFILES,bin,$(BROWSER_BIN)) $(call PKGFILES,data/mq,$(BROWSER_MQ)) $(call PKGFILES,data/browser/alfi,$(BROWSER_ALFI)) $(call PKGFILES,data/menu,$(BROWSER_MENU))

$(DIR_BUILDPKG)/browser.pkg: $(BROWSER_BIN) $(BROWSER_MQ) $(BROWSER_ALFI) $(BROWSER_MENU)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/browser
	@mkdir -p $(DIR_BUILDPKG)/browser/bin $(DIR_BUILDPKG)/browser/data/mq $(DIR_BUILDPKG)/browser/data/browser/alfi $(DIR_BUILDPKG)/browser/data/menu
	@cp $(BROWSER_BIN) $(DIR_BUILDPKG)/browser/bin
	@cp $(BROWSER_MQ) $(DIR_BUILDPKG)/browser/data/mq
	@cp $(BROWSER_ALFI) $(DIR_BUILDPKG)/browser/data/browser/alfi
	@cp $(BROWSER_MENU) $(DIR_BUILDPKG)/browser/data/menu
	@tar -czf $@ -C $(DIR_BUILDPKG)/browser .
