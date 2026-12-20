VOLUME_INITRD_DATA:=\
    $(DIR_PKG)/volume-initrd/data \

PKG_volume-initrd:=$(foreach file,$(shell cd $(VOLUME_INITRD_DATA) && find * -type f),data/$(file):$(strip $(VOLUME_INITRD_DATA))/$(file))

$(DIR_BUILDPKG)/volume-initrd.pkg: $(shell find $(VOLUME_INITRD_DATA))
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/volume-initrd
	@mkdir -p $(DIR_BUILDPKG)/volume-initrd
	@cp -r $(VOLUME_INITRD_DATA) $(DIR_BUILDPKG)/volume-initrd/data
	@tar -czf $@ -C $(DIR_BUILDPKG)/volume-initrd .
