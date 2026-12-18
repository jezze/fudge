ASM_BIN:=\
    $(DIR_SRC)/asm/asm \

ASM_CONFIG:=\
    $(DIR_SRC)/asm/mqs/asm.mqs \

$(DIR_BUILDPKG)/asm.tar.gz: $(ASM_BIN) $(ASM_CONFIG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/asm
	@mkdir -p $(DIR_BUILDPKG)/asm/bin $(DIR_BUILDPKG)/asm/data/config
	@cp $(ASM_BIN) $(DIR_BUILDPKG)/asm/bin
	@cp $(ASM_CONFIG) $(DIR_BUILDPKG)/asm/data/config
	@tar -czf $@ -C $(DIR_BUILDPKG)/asm .
