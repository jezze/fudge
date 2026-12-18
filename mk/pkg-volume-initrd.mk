VOLUME_INITRD_DATA:=\
    $(DIR_PKG)/volume-initrd/data \

$(DIR_BUILDPKG)/volume-initrd.tar.gz: $(shell find $(VOLUME_INITRD_DATA))
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/volume-initrd
	@mkdir -p $(DIR_BUILDPKG)/volume-initrd
	@cp -r $(VOLUME_INITRD_DATA) $(DIR_BUILDPKG)/volume-initrd/data
	@tar -czf $@ -C $(DIR_BUILDPKG)/volume-initrd .
