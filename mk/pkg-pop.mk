POP_BIN:=\
    $(DIR_PKG)/pop/src/pop \

POP_MQ:=\
    $(DIR_PKG)/pop/mq/pop.mqs \

POP_ALFI:=\
    $(DIR_PKG)/pop/alfi/pop.alfi \

POP_GAME:=\
    $(DIR_PKG)/pop/game \

POP_MENU:=\
    $(DIR_PKG)/pop/menu/pop.mq \

PKG_pop:=$(call PKGFILES,bin,$(POP_BIN)) $(call PKGFILES,data/mq,$(POP_MQ)) $(call PKGFILES,data/pop/alfi,$(POP_ALFI)) $(foreach file,$(shell cd $(POP_GAME) && find * -type f),data/pop/game/$(file):$(strip $(POP_GAME))/$(file)) $(call PKGFILES,data/menu,$(POP_MENU))

$(DIR_BUILDPKG)/pop.pkg: $(POP_BIN) $(POP_MQ) $(POP_ALFI) $(shell find $(POP_GAME)) $(POP_MENU)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/pop
	@mkdir -p $(DIR_BUILDPKG)/pop/bin $(DIR_BUILDPKG)/pop/data/mq $(DIR_BUILDPKG)/pop/data/pop/alfi $(DIR_BUILDPKG)/pop/data/menu
	@cp $(POP_BIN) $(DIR_BUILDPKG)/pop/bin
	@cp $(POP_MQ) $(DIR_BUILDPKG)/pop/data/mq
	@cp $(POP_ALFI) $(DIR_BUILDPKG)/pop/data/pop/alfi
	@cp -r $(POP_GAME) $(DIR_BUILDPKG)/pop/data/pop/game
	@cp $(POP_MENU) $(DIR_BUILDPKG)/pop/data/menu
	@tar -czf $@ -C $(DIR_BUILDPKG)/pop .
