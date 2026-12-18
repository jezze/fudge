CONFIG:=config
KERNEL:=fudge
RAMDISK_TYPE:=cpio
RAMDISK:=$(KERNEL).$(RAMDISK_TYPE)
RAMDISK_DATA:=alfi config font ssl wallpaper-small.png help.txt keys motd.txt sh toffee
ROOT_DATA:=$(filter-out $(RAMDISK_DATA),$(notdir $(wildcard data/*)))
INIT=init
ISO_TYPE:=iso
ISO=$(KERNEL).$(ISO_TYPE)
TESTRAMDISK:=$(KERNEL).test.$(RAMDISK_TYPE)
TESTISO:=$(KERNEL).test.$(ISO_TYPE)
DIR_BUILD:=build
DIR_BUILDBOOT:=$(DIR_BUILD)/boot
DIR_BUILDPKG:=$(DIR_BUILD)/pkg
DIR_BUILDINITRD:=$(DIR_BUILD)/initrd
DIR_BUILDTESTINITRD:=$(DIR_BUILD)/testinitrd
DIR_BUILDTESTISO:=$(DIR_BUILD)/testiso
DIR_BUILDROOT:=$(DIR_BUILD)/root
DIR_BUILDSRC:=$(DIR_BUILD)/src
DIR_BUILDUEFI:=$(DIR_BUILD)/uefi
DIR_INCLUDE:=include
DIR_ISO:=iso
DIR_MK:=mk
DIR_LIB:=lib
DIR_SRC:=src
DIR_TEST:=test
DIR_INSTALL:=/boot
REPORT:=report.xml
EMPTY:=
SPACE:=$(EMPTY) $(EMPTY)
BUILDFILE:=$(KERNEL).build

.PHONY: all clean check check-full install help test
.SUFFIXES:

all: $(DIR_BUILDBOOT) $(DIR_BUILDROOT) $(DIR_BUILDUEFI)

clean:
	@rm -rf $(DIR_BUILD) $(DIR_ISO) $(KERNEL) $(RAMDISK) $(ISO) $(OBJ) $(DEP) $(LIB) $(BIN) $(KBIN) $(KMAP) $(KMOD) $(REPORT) $(TESTBIN) $(TESTRAMDISK) $(TESTISO)

check:
	@cppcheck -I$(DIR_INCLUDE) -I$(DIR_LIB) -I$(DIR_SRC) --std=c89 --report-progress --xml --enable=all --check-level=exhaustive --suppress=unusedStructMember --suppress=constParameterPointer --suppress=constVariablePointer --suppress=constParameterCallback --suppress=unusedFunction --suppress=cert-API01-C --suppress=cert-EXP15-C --suppress=cert-STR05-C . 2> $(REPORT)

check-full:
	@cppcheck -I$(DIR_INCLUDE) -I$(DIR_LIB) -I$(DIR_SRC) --std=c89 --report-progress --xml --enable=all --check-level=exhaustive . 2> $(REPORT)

install: $(DIR_INSTALL)/$(KERNEL) $(DIR_INSTALL)/$(RAMDISK) $(DIR_INSTALL)/bin/$(INIT)

aarch64-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=aarch64" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=aarch64-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

arm-integratorcp:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=arm" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=integratorcp" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=arm-unknown-eabi" >> $(DIR_MK)/$(CONFIG).mk

m68k-amiga:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=m68k" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=amiga" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=m68k-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

m68k-m68kvirt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=m68k" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=m68kvirt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=m68k-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

riscv32-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=riscv32" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=riscv32-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

riscv64-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=riscv64" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=riscv64-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86-mboot:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=mboot" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=i386-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86-mboot2:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=mboot2" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=i386-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86_64-mboot2:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86_64" > $(DIR_MK)/$(CONFIG).mk
	@echo "LOADER:=mboot2" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=x86_64-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

help:
	@echo "Set the configuration first:"
	@echo ""
	@echo "  $$ make <config>"
	@echo ""
	@echo "Where <config> is one of the following:"
	@echo ""
	@echo "  aarch64-virt"
	@echo "  arm-integratorcp"
	@echo "  m68k-amiga"
	@echo "  m68k-m68kvirt"
	@echo "  riscv32-virt"
	@echo "  riscv64-virt"
	@echo "  x86-mboot"
	@echo "  x86-mboot2"
	@echo "  x86_64-mboot2"
	@echo ""
	@echo "Then build and clean:"
	@echo ""
	@echo "  $$ make"
	@echo ""
	@echo "To build the test boot (run it with test/run):"
	@echo ""
	@echo "  $$ make test"
	@echo ""
	@echo "To clean:"
	@echo ""
	@echo "  $$ make clean"
	@echo ""

-include $(DIR_MK)/$(CONFIG).mk

ifeq ($(TARGET),)
ifneq ($(filter-out aarch64-% arm-% m68k-% riscv32-% riscv64-% x86-% x86_64-% help,$(or $(MAKECMDGOALS),all)),)
$(error No configuration in $(DIR_MK)/$(CONFIG).mk, set one with make <config> (make help lists them))
endif
else
include $(DIR_MK)/$(ARCH)-$(LOADER).mk
MODULES_ARCH:=$(firstword $(wildcard data/config/modules-$(ARCH)-$(LOADER).mq) data/config/modules-$(ARCH).mq)
include $(DIR_LIB)/rules.mk
include $(DIR_SRC)/rules.mk
include $(DIR_TEST)/rules.mk
include $(DIR_MK)/build-initrd.mk
include $(DIR_MK)/build-root.mk
-include $(DEP)
PKGNAME=$(word 2,$(subst /, ,$(1)))
PKGFILESOF=$(filter $(DIR_SRC)/$(1)/%,$(PKGFILES))
PKGDEPSOF=$(foreach file,$(call PKGFILESOF,$(1)),$(firstword $(subst :, ,$(file))))
PKG:=$(sort $(foreach file,$(filter $(DIR_SRC)/%,$(PKGFILES)),$(call PKGNAME,$(file))))
INITRD_FILES:=$(foreach pkg,$(filter $(PKG),$(INITRD_PKG)),$(call PKGFILESOF,$(pkg)))
INITRD_BIN:=$(patsubst %:bin,%,$(filter %:bin,$(INITRD_FILES)))
INITRD_CONFIG:=$(patsubst %:data/config,%,$(filter %:data/config,$(INITRD_FILES)))
endif

test: $(TESTRAMDISK) $(if $(filter mboot2,$(LOADER)),$(TESTISO))

$(DIR_BUILD):
	@echo BUILD $@
	@mkdir -p $@

$(DIR_BUILDBOOT): $(KERNEL) $(RAMDISK) $(DIR_SRC)/utils/$(INIT) | $(DIR_BUILD)
	@echo BUILD BOOT $@
	@rm -rf $@
	@mkdir -p $@
	@cp $(KERNEL) $@
	@cp $(RAMDISK) $@
	@mkdir -p $@/bin
	@cp $(DIR_SRC)/utils/$(INIT) $@/bin
	@mkdir -p $@/efi
	@mkdir -p $@/grub
	$(if $(wildcard grub/$(LOADER).cfg),@cp -f grub/$(LOADER).cfg $@/grub/grub.cfg)

$(DIR_BUILDINITRD): $(patsubst %,$(DIR_BUILDPKG)/%.tar.gz,$(filter $(PKG),$(INITRD_PKG))) $(MODULES_ARCH) $(shell find $(addprefix data/,$(RAMDISK_DATA))) | $(DIR_BUILD)
	@echo BUILD INITRD $@
	@rm -rf $@
	@mkdir -p $@
	@for pkg in $(filter %.tar.gz,$^); do tar -xzf $$pkg -C $@ || exit 1; done
	@mkdir -p $@/data
	@cp -r $(addprefix data/,$(RAMDISK_DATA)) $@/data
	@cp $(MODULES_ARCH) $@/data/config/modules-arch.mq

$(DIR_BUILDROOT): $(patsubst %,$(DIR_BUILDPKG)/%.tar.gz,$(PKG)) $(LIB) $(DIR_BUILDSRC)/$(BUILDFILE) $(shell find $(addprefix data/,$(ROOT_DATA))) | $(DIR_BUILD)
	@echo BUILD ROOT $@
	@rm -rf $@
	@mkdir -p $@
	@for pkg in $(patsubst %,$(DIR_BUILDPKG)/%.tar.gz,$(filter $(PKG),$(ROOT_PKG))); do tar -xzf $$pkg -C $@ || exit 1; done
	@mkdir -p $@/pkg
	@cp $(patsubst %,$(DIR_BUILDPKG)/%.tar.gz,$(PKG)) $@/pkg
	@mkdir -p $@/boot
	@mkdir -p $@/lib
	@cp $(LIB) $@/lib
	@mkdir -p $@/data
	@cp -r $(addprefix data/,$(ROOT_DATA)) $@/data
	@cp -r $(DIR_BUILDSRC) $@/src

$(DIR_BUILDSRC): | $(DIR_BUILD)
	@echo BUILD $@
	@mkdir -p $@

$(DIR_BUILDPKG): | $(DIR_BUILD)
	@echo BUILD $@
	@mkdir -p $@

.SECONDEXPANSION:
$(DIR_BUILDPKG)/%.tar.gz: $$(call PKGDEPSOF,$$*) | $(DIR_BUILDPKG)
	@echo PKG $@
	@rm -rf $(DIR_BUILDPKG)/$*
	@for file in $(call PKGFILESOF,$*); do mkdir -p $(DIR_BUILDPKG)/$*/$${file#*:} && cp $${file%:*} $(DIR_BUILDPKG)/$*/$${file#*:} || exit 1; done
	@tar -czf $@ -C $(DIR_BUILDPKG)/$* .

$(DIR_BUILDUEFI):
	@echo BUILD UEFI $@
	@mkdir -p $@
	@mkdir -p $@/EFI/BOOT

$(DIR_ISO): $(KERNEL) $(RAMDISK) $(DIR_SRC)/utils/$(INIT)
	@echo ISO $@
	@rm -rf $@
	@mkdir -p $@/bin
	@mkdir -p $@/boot/grub
	@cp $(KERNEL) $@
	@cp $(RAMDISK) $@
	@cp $(DIR_SRC)/utils/$(INIT) $@/bin
	@cp grub/$(LOADER).cfg $@/boot/grub/grub.cfg

$(KERNEL): $(DIR_SRC)/kernel/$(KERNEL)
	@echo KERNEL $@
	@cp $^ $@

$(KERNEL).tar: $(DIR_BUILDINITRD)
	@echo RAMDISK $@
	@tar -cf $@ $^

$(KERNEL).cpio: $(DIR_BUILDINITRD)
	@echo RAMDISK $@
	@find $^ -depth | cpio -o -H newc > $@

.INTERMEDIATE: $(patsubst %.c,%.s,$(wildcard $(BUILDOBJ:.o=.c)))

$(DIR_BUILDSRC)/%.s: %.s %.o | $(DIR_BUILDSRC)
	@echo SRC $@
	@mkdir -p $(@D)
	@cp $< $@

$(DIR_BUILDSRC)/$(BUILDFILE): $(addprefix $(DIR_BUILDSRC)/,$(BUILDOBJ:.o=.s)) $(INITRD_CONFIG) $(shell find $(addprefix data/,$(RAMDISK_DATA))) | $(DIR_BUILDSRC)
	@echo BUILD $@
	@rm -rf $(DIR_BUILDSRC)/$(DIR_MK) $(DIR_BUILDSRC)/data
	@mkdir -p $(DIR_BUILDSRC)/$(DIR_MK) $(DIR_BUILDSRC)/data
	@cp $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KBIN) $(LD_FLAGS_KMOD))) $(DIR_BUILDSRC)/$(DIR_MK)
	@cp -r $(addprefix data/,$(RAMDISK_DATA)) $(DIR_BUILDSRC)/data
	@cp --parents $(INITRD_CONFIG) $(DIR_BUILDSRC)
	$(file >$@,# Generated by make from the rules.mk files)
	$(foreach object,$(sort $(BUILDOBJ)),$(file >>$@,asm -arch $(ARCH) $(object:.o=.s) $(object)))
	$(foreach step,$(BUILDSTEPS),$(file >>$@,$(subst |,$(SPACE),$(step))))
	$(file >>$@,cp $(DIR_SRC)/kernel/$(KERNEL) $(KERNEL))
	$(file >>$@,mkdir -parents on $(addprefix $(DIR_BUILDINITRD)/,boot bin kernel $(addprefix data/,$(shell cd data && find $(RAMDISK_DATA) -type d))))
	$(file >>$@,cp $(KERNEL) $(DIR_BUILDINITRD)/boot)
	$(foreach bin,$(INITRD_BIN),$(file >>$@,cp $(bin) $(DIR_BUILDINITRD)/bin))
	$(foreach data,$(shell cd data && find $(RAMDISK_DATA) -type f),$(file >>$@,cp data/$(data) $(DIR_BUILDINITRD)/data/$(data)))
	$(foreach config,$(INITRD_CONFIG),$(file >>$@,cp $(config) $(DIR_BUILDINITRD)/data/config/$(notdir $(config))))
	$(file >>$@,cp $(MODULES_ARCH) $(DIR_BUILDINITRD)/data/config/modules-arch.mq)
	$(foreach kernel,$(KMAP) $(KMOD),$(file >>$@,cp $(kernel) $(DIR_BUILDINITRD)/kernel))
	$(file >>$@,cpio -create on $(DIR_BUILDINITRD) $(RAMDISK))

$(KERNEL).iso: $(DIR_ISO)
	@echo ISO $@
	@grub-mkrescue -o $@ $^ -- -volid FUDGE_MEDIA

$(DIR_INSTALL)/$(KERNEL): $(KERNEL)
	@echo INSTALL $@
	@install -m 644 $^ $@

$(DIR_INSTALL)/$(RAMDISK): $(RAMDISK)
	@echo INSTALL $@
	@install -m 644 $^ $@

$(DIR_INSTALL)/bin/$(INIT): $(DIR_SRC)/utils/$(INIT)
	@echo INSTALL $@
	@install -D -m 644 $^ $@
