include $(DIR_SRC)/asm/rules.mk
include $(DIR_SRC)/browser/rules.mk
ifneq ($(filter x86 x86_64,$(ARCH)),)
include $(DIR_SRC)/demo/rules.mk
endif
ifneq ($(filter x86 x86_64 riscv32 riscv64 m68k arm,$(ARCH)),)
include $(DIR_SRC)/doom/rules.mk
endif
include $(DIR_SRC)/gameboy/rules.mk
include $(DIR_SRC)/nes/rules.mk
include $(DIR_SRC)/pop/rules.mk
include $(DIR_SRC)/snes/rules.mk
include $(DIR_SRC)/kernel/rules.mk
include $(DIR_SRC)/modules/rules.mk
include $(firstword $(wildcard $(DIR_SRC)/modules/rules.$(ARCH)-$(LOADER).mk) $(DIR_SRC)/modules/rules.$(ARCH).mk)
include $(DIR_SRC)/utils/rules.mk
include $(DIR_SRC)/wm/rules.mk
include $(DIR_SRC)/wpanel/rules.mk
include $(DIR_SRC)/wutils/rules.mk
