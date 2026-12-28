SRV_BIN:=\
    $(DIR_PKG)/srv/src/audiosrv \
    $(DIR_PKG)/srv/src/cdfssrv \
    $(DIR_PKG)/srv/src/configsrv \
    $(DIR_PKG)/srv/src/dhcpsrv \
    $(DIR_PKG)/srv/src/ext2srv \
    $(DIR_PKG)/srv/src/fatsrv \
    $(DIR_PKG)/srv/src/mountsrv \
    $(DIR_PKG)/srv/src/p9psrv \

SRV_MQ:=\
    $(DIR_PKG)/srv/mq/audiosrv.mqs \
    $(DIR_PKG)/srv/mq/cdfssrv.mqs \
    $(DIR_PKG)/srv/mq/configsrv.mqs \
    $(DIR_PKG)/srv/mq/dhcpsrv.mqs \
    $(DIR_PKG)/srv/mq/ext2srv.mqs \
    $(DIR_PKG)/srv/mq/fatsrv.mqs \
    $(DIR_PKG)/srv/mq/mountsrv.mqs \
    $(DIR_PKG)/srv/mq/p9psrv.mqs \

PKG_srv:=$(call PKGFILES,bin,$(SRV_BIN)) $(call PKGFILES,data/mq,$(SRV_MQ))

$(DIR_BUILDPKG)/srv.pkg: $(SRV_BIN) $(SRV_MQ)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/srv
	@mkdir -p $(DIR_BUILDPKG)/srv/bin $(DIR_BUILDPKG)/srv/data/mq
	@cp $(SRV_BIN) $(DIR_BUILDPKG)/srv/bin
	@cp $(SRV_MQ) $(DIR_BUILDPKG)/srv/data/mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/srv .
