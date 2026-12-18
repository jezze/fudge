VOLUME_ROOT_DATA:=\
    $(DIR_PKG)/volume-root/data \

$(DIR_BUILDPKG)/volume-root.tar.gz: $(shell find $(VOLUME_ROOT_DATA))
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/volume-root
	@mkdir -p $(DIR_BUILDPKG)/volume-root
	@cp -r $(VOLUME_ROOT_DATA) $(DIR_BUILDPKG)/volume-root/data
	@tar -czf $@ -C $(DIR_BUILDPKG)/volume-root .
