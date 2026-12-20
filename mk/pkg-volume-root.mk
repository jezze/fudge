VOLUME_ROOT_DATA:=\
    $(DIR_PKG)/volume-root/data \

PKG_volume-root:=$(foreach file,$(shell cd $(VOLUME_ROOT_DATA) && find * -type f),data/$(file):$(strip $(VOLUME_ROOT_DATA))/$(file))

$(DIR_BUILDPKG)/volume-root.pkg: $(shell find $(VOLUME_ROOT_DATA))
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/volume-root
	@mkdir -p $(DIR_BUILDPKG)/volume-root
	@cp -r $(VOLUME_ROOT_DATA) $(DIR_BUILDPKG)/volume-root/data
	@tar -czf $@ -C $(DIR_BUILDPKG)/volume-root .
