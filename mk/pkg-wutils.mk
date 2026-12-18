WUTILS_BIN:=\
    $(DIR_PKG)/wutils/src/wabout \
    $(DIR_PKG)/wutils/src/wdisk \
    $(DIR_PKG)/wutils/src/wmonitor \
    $(DIR_PKG)/wutils/src/winstall \
    $(DIR_PKG)/wutils/src/wedit \
    $(DIR_PKG)/wutils/src/wcalc \
    $(DIR_PKG)/wutils/src/wfile \
    $(DIR_PKG)/wutils/src/wconnect \
    $(DIR_PKG)/wutils/src/wshell \
    $(DIR_PKG)/wutils/src/wsettings \
    $(DIR_PKG)/wutils/src/wimage \

WUTILS_MQ:=\
    $(DIR_PKG)/wutils/schema/wabout.mqs \
    $(DIR_PKG)/wutils/schema/wdisk.mqs \
    $(DIR_PKG)/wutils/schema/wmonitor.mqs \
    $(DIR_PKG)/wutils/schema/winstall.mqs \
    $(DIR_PKG)/wutils/schema/wedit.mqs \
    $(DIR_PKG)/wutils/schema/wcalc.mqs \
    $(DIR_PKG)/wutils/schema/wfile.mqs \
    $(DIR_PKG)/wutils/schema/wconnect.mqs \
    $(DIR_PKG)/wutils/schema/wshell.mqs \
    $(DIR_PKG)/wutils/schema/wsettings.mqs \
    $(DIR_PKG)/wutils/schema/wimage.mqs \

WUTILS_ALFI:=\
    $(DIR_PKG)/wutils/alfi/wabout.alfi \
    $(DIR_PKG)/wutils/alfi/wcalc.alfi \
    $(DIR_PKG)/wutils/alfi/wconnect.alfi \
    $(DIR_PKG)/wutils/alfi/wdisk.alfi \
    $(DIR_PKG)/wutils/alfi/wedit.alfi \
    $(DIR_PKG)/wutils/alfi/wfile.alfi \
    $(DIR_PKG)/wutils/alfi/wimage.alfi \
    $(DIR_PKG)/wutils/alfi/winstall.alfi \
    $(DIR_PKG)/wutils/alfi/wmonitor.alfi \
    $(DIR_PKG)/wutils/alfi/wsettings.alfi \
    $(DIR_PKG)/wutils/alfi/wshell.alfi \

$(DIR_BUILDPKG)/wutils.tar.gz: $(WUTILS_BIN) $(WUTILS_MQ) $(WUTILS_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wutils
	@mkdir -p $(DIR_BUILDPKG)/wutils/bin $(DIR_BUILDPKG)/wutils/data/mq $(DIR_BUILDPKG)/wutils/data/alfi
	@cp $(WUTILS_BIN) $(DIR_BUILDPKG)/wutils/bin
	@cp $(WUTILS_MQ) $(DIR_BUILDPKG)/wutils/data/mq
	@cp $(WUTILS_ALFI) $(DIR_BUILDPKG)/wutils/data/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wutils .
