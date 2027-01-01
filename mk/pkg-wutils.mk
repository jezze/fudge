WUTILS_BIN:=\
    $(DIR_PKG)/wutils/src/wabout \
    $(DIR_PKG)/wutils/src/wdisk \
    $(DIR_PKG)/wutils/src/wmonitor \
    $(DIR_PKG)/wutils/src/winstall \
    $(DIR_PKG)/wutils/src/wupdate \
    $(DIR_PKG)/wutils/src/wedit \
    $(DIR_PKG)/wutils/src/wcalc \
    $(DIR_PKG)/wutils/src/wfile \
    $(DIR_PKG)/wutils/src/wconnect \
    $(DIR_PKG)/wutils/src/wshell \
    $(DIR_PKG)/wutils/src/wsettings \
    $(DIR_PKG)/wutils/src/wimage \
    $(DIR_PKG)/wutils/src/walfi \
    $(DIR_PKG)/wutils/src/wclock \
    $(DIR_PKG)/wutils/src/wmenu \
    $(DIR_PKG)/wutils/src/wnotify \

WUTILS_MQ:=\
    $(DIR_PKG)/wutils/mq/wabout.mqs \
    $(DIR_PKG)/wutils/mq/wdisk.mqs \
    $(DIR_PKG)/wutils/mq/wmonitor.mqs \
    $(DIR_PKG)/wutils/mq/winstall.mqs \
    $(DIR_PKG)/wutils/mq/wupdate.mqs \
    $(DIR_PKG)/wutils/mq/wedit.mqs \
    $(DIR_PKG)/wutils/mq/wcalc.mqs \
    $(DIR_PKG)/wutils/mq/wfile.mqs \
    $(DIR_PKG)/wutils/mq/wconnect.mqs \
    $(DIR_PKG)/wutils/mq/wshell.mqs \
    $(DIR_PKG)/wutils/mq/wsettings.mqs \
    $(DIR_PKG)/wutils/mq/wimage.mqs \
    $(DIR_PKG)/wutils/mq/walfi.mqs \
    $(DIR_PKG)/wutils/mq/wclock.mqs \
    $(DIR_PKG)/wutils/mq/wmenu.mqs \
    $(DIR_PKG)/wutils/mq/wnotify.mqs \

WUTILS_ALFI:=\
    $(DIR_PKG)/wutils/alfi/panel.alfi \
    $(DIR_PKG)/wutils/alfi/quit.alfi \
    $(DIR_PKG)/wutils/alfi/wabout.alfi \
    $(DIR_PKG)/wutils/alfi/wcalc.alfi \
    $(DIR_PKG)/wutils/alfi/wconnect.alfi \
    $(DIR_PKG)/wutils/alfi/wdisk.alfi \
    $(DIR_PKG)/wutils/alfi/wedit.alfi \
    $(DIR_PKG)/wutils/alfi/wfile.alfi \
    $(DIR_PKG)/wutils/alfi/wimage.alfi \
    $(DIR_PKG)/wutils/alfi/winstall.alfi \
    $(DIR_PKG)/wutils/alfi/wupdate.alfi \
    $(DIR_PKG)/wutils/alfi/wmonitor.alfi \
    $(DIR_PKG)/wutils/alfi/wsettings.alfi \
    $(DIR_PKG)/wutils/alfi/wshell.alfi \

PKG_wutils:=$(call PKGFILES,bin,$(WUTILS_BIN)) $(call PKGFILES,data/mq,$(WUTILS_MQ)) $(call PKGFILES,data/wutils/alfi,$(WUTILS_ALFI))

$(DIR_BUILDPKG)/wutils.pkg: $(WUTILS_BIN) $(WUTILS_MQ) $(WUTILS_ALFI)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/wutils
	@mkdir -p $(DIR_BUILDPKG)/wutils/bin $(DIR_BUILDPKG)/wutils/data/mq $(DIR_BUILDPKG)/wutils/data/wutils/alfi
	@cp $(WUTILS_BIN) $(DIR_BUILDPKG)/wutils/bin
	@cp $(WUTILS_MQ) $(DIR_BUILDPKG)/wutils/data/mq
	@cp $(WUTILS_ALFI) $(DIR_BUILDPKG)/wutils/data/wutils/alfi
	@tar -czf $@ -C $(DIR_BUILDPKG)/wutils .
