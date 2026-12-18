ASM_BIN:=\
    $(DIR_SRC)/asm/asm \

ASM_MQ:=\
    $(DIR_SRC)/asm/schema/asm.mqs \

$(DIR_BUILDPKG)/asm.tar.gz: $(ASM_BIN) $(ASM_MQ)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/asm
	@mkdir -p $(DIR_BUILDPKG)/asm/bin $(DIR_BUILDPKG)/asm/data/mq
	@cp $(ASM_BIN) $(DIR_BUILDPKG)/asm/bin
	@cp $(ASM_MQ) $(DIR_BUILDPKG)/asm/data/mq
	@tar -czf $@ -C $(DIR_BUILDPKG)/asm .
