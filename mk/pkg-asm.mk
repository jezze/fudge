ASM_BIN:=\
    $(DIR_PKG)/asm/src/asm \

ASM_MQ:=\
    $(DIR_PKG)/asm/mq/asm.mqs \

PKG_asm:=$(call PKGFILES,bin,$(ASM_BIN)) $(call PKGFILES,data/mq,$(ASM_MQ))

$(DIR_BUILDPKG)/asm.pkg: $(ASM_BIN) $(ASM_MQ)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/asm
	@mkdir -p $(DIR_BUILDPKG)/asm/bin $(DIR_BUILDPKG)/asm/data/mq
	@cp $(ASM_BIN) $(DIR_BUILDPKG)/asm/bin
	@cp $(ASM_MQ) $(DIR_BUILDPKG)/asm/data/mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/asm .
