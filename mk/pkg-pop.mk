POP_BIN:=\
    $(DIR_PKG)/pop/src/pop \

POP_MQ:=\
    $(DIR_PKG)/pop/mq/pop.mqs \

POP_ALFI:=\
    $(DIR_PKG)/pop/alfi/pop.alfi \

POP_DATA:=\
    $(DIR_PKG)/pop/data \

$(DIR_BUILDPKG)/pop.tar.gz: $(POP_BIN) $(POP_MQ) $(POP_ALFI) $(shell find $(POP_DATA))
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/pop
	@mkdir -p $(DIR_BUILDPKG)/pop/bin $(DIR_BUILDPKG)/pop/data/mq $(DIR_BUILDPKG)/pop/data/alfi
	@cp $(POP_BIN) $(DIR_BUILDPKG)/pop/bin
	@cp $(POP_MQ) $(DIR_BUILDPKG)/pop/data/mq
	@cp $(POP_ALFI) $(DIR_BUILDPKG)/pop/data/alfi
	@cp -r $(POP_DATA) $(DIR_BUILDPKG)/pop/data/pop
	@tar -czf $@ -C $(DIR_BUILDPKG)/pop .
