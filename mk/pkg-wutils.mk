WUTILS_BIN:=\
    $(DIR_SRC)/wutils/wabout \
    $(DIR_SRC)/wutils/wdisk \
    $(DIR_SRC)/wutils/wmonitor \
    $(DIR_SRC)/wutils/winstall \
    $(DIR_SRC)/wutils/wedit \
    $(DIR_SRC)/wutils/wcalc \
    $(DIR_SRC)/wutils/wfile \
    $(DIR_SRC)/wutils/wconnect \
    $(DIR_SRC)/wutils/wshell \
    $(DIR_SRC)/wutils/wsettings \
    $(DIR_SRC)/wutils/wimage \

WUTILS_CONFIG:=\
    $(DIR_SRC)/wutils/mqs/wabout.mqs \
    $(DIR_SRC)/wutils/mqs/wdisk.mqs \
    $(DIR_SRC)/wutils/mqs/wmonitor.mqs \
    $(DIR_SRC)/wutils/mqs/winstall.mqs \
    $(DIR_SRC)/wutils/mqs/wedit.mqs \
    $(DIR_SRC)/wutils/mqs/wcalc.mqs \
    $(DIR_SRC)/wutils/mqs/wfile.mqs \
    $(DIR_SRC)/wutils/mqs/wconnect.mqs \
    $(DIR_SRC)/wutils/mqs/wshell.mqs \
    $(DIR_SRC)/wutils/mqs/wsettings.mqs \
    $(DIR_SRC)/wutils/mqs/wimage.mqs \

WUTILS_ALFI:=\
    $(DIR_SRC)/wutils/alfi/wabout.alfi \
    $(DIR_SRC)/wutils/alfi/wcalc.alfi \
    $(DIR_SRC)/wutils/alfi/wconnect.alfi \
    $(DIR_SRC)/wutils/alfi/wdisk.alfi \
    $(DIR_SRC)/wutils/alfi/wedit.alfi \
    $(DIR_SRC)/wutils/alfi/wfile.alfi \
    $(DIR_SRC)/wutils/alfi/wimage.alfi \
    $(DIR_SRC)/wutils/alfi/winstall.alfi \
    $(DIR_SRC)/wutils/alfi/wmonitor.alfi \
    $(DIR_SRC)/wutils/alfi/wsettings.alfi \
    $(DIR_SRC)/wutils/alfi/wshell.alfi \

$(DIR_BUILDPKG)/wutils.tar.gz: $(WUTILS_BIN) $(WUTILS_CONFIG) $(WUTILS_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wutils
	@mkdir -p $(DIR_BUILDPKG)/wutils/bin $(DIR_BUILDPKG)/wutils/data/config $(DIR_BUILDPKG)/wutils/data/alfi
	@cp $(WUTILS_BIN) $(DIR_BUILDPKG)/wutils/bin
	@cp $(WUTILS_CONFIG) $(DIR_BUILDPKG)/wutils/data/config
	@cp $(WUTILS_ALFI) $(DIR_BUILDPKG)/wutils/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wutils .
