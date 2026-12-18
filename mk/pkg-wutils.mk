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
    $(DIR_SRC)/wutils/wabout.mqs \
    $(DIR_SRC)/wutils/wdisk.mqs \
    $(DIR_SRC)/wutils/wmonitor.mqs \
    $(DIR_SRC)/wutils/winstall.mqs \
    $(DIR_SRC)/wutils/wedit.mqs \
    $(DIR_SRC)/wutils/wcalc.mqs \
    $(DIR_SRC)/wutils/wfile.mqs \
    $(DIR_SRC)/wutils/wconnect.mqs \
    $(DIR_SRC)/wutils/wshell.mqs \
    $(DIR_SRC)/wutils/wsettings.mqs \
    $(DIR_SRC)/wutils/wimage.mqs \

WUTILS_ALFI:=\
    $(DIR_SRC)/wutils/wabout.alfi \
    $(DIR_SRC)/wutils/wcalc.alfi \
    $(DIR_SRC)/wutils/wconnect.alfi \
    $(DIR_SRC)/wutils/wdisk.alfi \
    $(DIR_SRC)/wutils/wedit.alfi \
    $(DIR_SRC)/wutils/wfile.alfi \
    $(DIR_SRC)/wutils/wimage.alfi \
    $(DIR_SRC)/wutils/winstall.alfi \
    $(DIR_SRC)/wutils/wmonitor.alfi \
    $(DIR_SRC)/wutils/wsettings.alfi \
    $(DIR_SRC)/wutils/wshell.alfi \

$(DIR_BUILDPKG)/wutils.tar.gz: $(WUTILS_BIN) $(WUTILS_CONFIG) $(WUTILS_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wutils
	@mkdir -p $(DIR_BUILDPKG)/wutils/bin $(DIR_BUILDPKG)/wutils/data/config $(DIR_BUILDPKG)/wutils/data/alfi
	@cp $(WUTILS_BIN) $(DIR_BUILDPKG)/wutils/bin
	@cp $(WUTILS_CONFIG) $(DIR_BUILDPKG)/wutils/data/config
	@cp $(WUTILS_ALFI) $(DIR_BUILDPKG)/wutils/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wutils .
