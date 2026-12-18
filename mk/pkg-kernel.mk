KERNEL_BOOT:=\
    $(DIR_PKG)/kernel/src/$(KERNEL) \

KERNEL_MQ:=\
    $(DIR_PKG)/kernel/mq/modules.mq \

$(DIR_BUILDPKG)/kernel.tar.gz: $(KERNEL_BOOT) $(KMAP) $(KMOD) $(KERNEL_MQ) $(MODULES_ARCH)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/kernel
	@mkdir -p $(DIR_BUILDPKG)/kernel/boot $(DIR_BUILDPKG)/kernel/kernel $(DIR_BUILDPKG)/kernel/data/mq
	@cp $(KERNEL_BOOT) $(DIR_BUILDPKG)/kernel/boot
	@cp $(KMAP) $(KMOD) $(DIR_BUILDPKG)/kernel/kernel
	@cp $(KERNEL_MQ) $(DIR_BUILDPKG)/kernel/data/mq
	@cp $(MODULES_ARCH) $(DIR_BUILDPKG)/kernel/data/mq/modules-arch.mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/kernel .
