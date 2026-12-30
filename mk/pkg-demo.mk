DEMO_BIN:=\
    $(DIR_PKG)/demo/src/cube3d \
    $(DIR_PKG)/demo/src/demo \
    $(DIR_PKG)/demo/src/shaders \

DEMO_MQ:=\
    $(DIR_PKG)/demo/mq/cube3d.mqs \
    $(DIR_PKG)/demo/mq/demo.mqs \
    $(DIR_PKG)/demo/mq/shaders.mqs \

PKG_demo:=$(call PKGFILES,bin,$(DEMO_BIN)) $(call PKGFILES,data/mq,$(DEMO_MQ))

$(DIR_BUILDPKG)/demo.pkg: $(DEMO_BIN) $(DEMO_MQ)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/demo
	@mkdir -p $(DIR_BUILDPKG)/demo/bin $(DIR_BUILDPKG)/demo/data/mq
	@cp $(DEMO_BIN) $(DIR_BUILDPKG)/demo/bin
	@cp $(DEMO_MQ) $(DIR_BUILDPKG)/demo/data/mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/demo .
