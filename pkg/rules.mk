include $(DIR_PKG)/asm/rules.mk
include $(DIR_PKG)/browser/rules.mk
ifneq ($(filter x86 x86_64,$(ARCH)),)
include $(DIR_PKG)/demo/rules.mk
endif
ifneq ($(filter x86 x86_64 riscv32 riscv64 m68k arm,$(ARCH)),)
include $(DIR_PKG)/doom/rules.mk
endif
include $(DIR_PKG)/gameboy/rules.mk
include $(DIR_PKG)/nes/rules.mk
include $(DIR_PKG)/pop/rules.mk
include $(DIR_PKG)/snes/rules.mk
include $(DIR_PKG)/kernel/rules.mk
include $(DIR_PKG)/kernel/src/modules/rules.mk
include $(firstword $(wildcard $(DIR_PKG)/kernel/src/modules/rules.$(ARCH)-$(PLATFORM).mk) $(DIR_PKG)/kernel/src/modules/rules.$(ARCH).mk)
include $(DIR_PKG)/srv/rules.mk
include $(DIR_PKG)/utils/rules.mk
include $(DIR_PKG)/wm/rules.mk
include $(DIR_PKG)/wpanel/rules.mk
include $(DIR_PKG)/wutils/rules.mk
