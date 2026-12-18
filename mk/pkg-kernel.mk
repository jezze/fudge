KERNEL_BOOT:=\
    $(DIR_PKG)/kernel/src/$(KERNEL) \

$(DIR_BUILDPKG)/kernel.tar.gz: $(KERNEL_BOOT) $(KMAP) $(KMOD)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/kernel
	@mkdir -p $(DIR_BUILDPKG)/kernel/boot $(DIR_BUILDPKG)/kernel/kernel
	@cp $(KERNEL_BOOT) $(DIR_BUILDPKG)/kernel/boot
	@cp $(KMAP) $(KMOD) $(DIR_BUILDPKG)/kernel/kernel
	@tar -czf $@ -C $(DIR_BUILDPKG)/kernel .
