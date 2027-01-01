CONFIG:=config
KERNEL:=fudge
RAMDISK_TYPE:=cpio
RAMDISK:=$(KERNEL).$(RAMDISK_TYPE)
INIT=init
ISO_TYPE:=iso
ISO=$(KERNEL).$(ISO_TYPE)
TESTRAMDISK:=$(KERNEL).test.$(RAMDISK_TYPE)
TESTISO:=$(KERNEL).test.$(ISO_TYPE)
DIR_BUILD:=build
DIR_BUILDBOOT:=$(DIR_BUILD)/boot
DIR_BUILDPKG:=$(DIR_BUILD)/pkg
DIR_BUILDINITRD:=$(DIR_BUILD)/initrd
DIR_BUILDISO:=$(DIR_BUILD)/iso
DIR_BUILDTESTINITRD:=$(DIR_BUILD)/testinitrd
DIR_BUILDTESTISO:=$(DIR_BUILD)/testiso
DIR_BUILDROOT:=$(DIR_BUILD)/root
DIR_BUILDSRC:=$(DIR_BUILD)/src
DIR_BUILDUEFI:=$(DIR_BUILD)/uefi
DIR_INCLUDE:=include
DIR_MK:=mk
DIR_LIB:=lib
DIR_PKG:=pkg
DIR_TEST:=test
DIR_INSTALL:=/boot
REPORT:=report.xml
EMPTY:=
SPACE:=$(EMPTY) $(EMPTY)
BUILDFILE:=$(KERNEL).build
PKGFILES=$(foreach file,$(2),$(1)/$(notdir $(file)):$(file))
PKGDEST=$(word 1,$(subst :, ,$(1)))
PKGSOURCE=$(word 2,$(subst :, ,$(1)))
PKGDESTS=$(foreach entry,$(PKG_$(1)),$(call PKGDEST,$(entry)))
PKGDIRS=$(shell for dir in $(patsubst %/,%,$(sort $(dir $(call PKGDESTS,$(1))))); do while [ "$$dir" != . ]; do echo $$dir; dir=$$(dirname $$dir); done; done | sort -u)
PKGNAMES=$(basename $(notdir $(INITRD_PKG) $(ROOT_PKG)))
PKGDATA=$(filter-out $(BIN) $(KBIN) $(KMAP) $(KMOD),$(foreach pkg,$(PKGNAMES),$(foreach entry,$(PKG_$(pkg)),$(call PKGSOURCE,$(entry)))))
PKGTOPS=$(sort $(foreach dest,$(call PKGDESTS,$(1)),$(firstword $(subst /, ,$(dest)))))

.PHONY: all clean check check-full install help test
.SUFFIXES:

all: $(DIR_BUILDBOOT) $(DIR_BUILDROOT) $(DIR_BUILDUEFI)

clean:
	@rm -rf $(DIR_BUILD) $(KERNEL) $(RAMDISK) $(ISO) $(OBJ) $(DEP) $(LIB) $(BIN) $(KBIN) $(KMAP) $(KMOD) $(REPORT) $(TESTBIN) $(TESTRAMDISK) $(TESTISO)

check:
	@cppcheck -I$(DIR_INCLUDE) -I$(DIR_LIB) -I$(DIR_PKG)/kernel/src --std=c89 --report-progress --xml --enable=all --check-level=exhaustive --suppress=unusedStructMember --suppress=constParameterPointer --suppress=constVariablePointer --suppress=constParameterCallback --suppress=unusedFunction --suppress=cert-API01-C --suppress=cert-EXP15-C --suppress=cert-STR05-C . 2> $(REPORT)

check-full:
	@cppcheck -I$(DIR_INCLUDE) -I$(DIR_LIB) -I$(DIR_PKG)/kernel/src --std=c89 --report-progress --xml --enable=all --check-level=exhaustive . 2> $(REPORT)

install: $(DIR_INSTALL)/$(KERNEL) $(DIR_INSTALL)/$(RAMDISK) $(DIR_INSTALL)/bin/$(INIT)

aarch64-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=aarch64" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=aarch64-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

arm-integratorcp:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=arm" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=integratorcp" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=arm-unknown-eabi" >> $(DIR_MK)/$(CONFIG).mk

m68k-amiga:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=m68k" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=amiga" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=m68k-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

m68k-m68kvirt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=m68k" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=m68kvirt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=m68k-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

riscv32-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=riscv32" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=riscv32-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

riscv64-virt:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=riscv64" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=virt" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=riscv64-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86-mboot:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=mboot" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=i386-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86-mboot2:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=mboot2" >> $(DIR_MK)/$(CONFIG).mk
	@echo "TARGET:=i386-unknown-elf" >> $(DIR_MK)/$(CONFIG).mk

x86_64-mboot2:
	@echo "Writing configuration to $(DIR_MK)/$(CONFIG).mk"
	@echo "ARCH:=x86_64" > $(DIR_MK)/$(CONFIG).mk
	@echo "PLATFORM:=mboot2" >> $(DIR_MK)/$(CONFIG).mk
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

ifeq ($(PLATFORM),)
ifneq ($(filter-out aarch64-% arm-% m68k-% riscv32-% riscv64-% x86-% x86_64-% help,$(or $(MAKECMDGOALS),all)),)
$(error No configuration in $(DIR_MK)/$(CONFIG).mk, set one with make <config> (make help lists them))
endif
else
include $(DIR_MK)/$(ARCH)-$(PLATFORM).mk
MODULES_ARCH:=$(DIR_PKG)/kernel/mq/modules-$(ARCH)-$(PLATFORM).mq
include $(DIR_LIB)/rules.mk
include $(DIR_PKG)/rules.mk
include $(DIR_TEST)/rules.mk
include $(DIR_MK)/pkg-asm.mk
include $(DIR_MK)/pkg-browser.mk
include $(DIR_MK)/pkg-demo.mk
include $(DIR_MK)/pkg-doom.mk
include $(DIR_MK)/pkg-gameboy.mk
include $(DIR_MK)/pkg-kernel.mk
include $(DIR_MK)/pkg-nes.mk
include $(DIR_MK)/pkg-pop.mk
include $(DIR_MK)/pkg-snes.mk
include $(DIR_MK)/pkg-srv.mk
include $(DIR_MK)/pkg-utils.mk
include $(DIR_MK)/pkg-volume-initrd.mk
include $(DIR_MK)/pkg-volume-root.mk
include $(DIR_MK)/pkg-wm.mk
include $(DIR_MK)/pkg-wutils.mk
include $(DIR_MK)/build-initrd.mk
include $(DIR_MK)/build-root.mk
-include $(DEP)
endif

test: $(TESTRAMDISK) $(if $(filter mboot2,$(PLATFORM)),$(TESTISO))

$(DIR_BUILD):
	@echo BUILD $@
	@mkdir -p $@

$(DIR_BUILDBOOT): $(KERNEL) $(RAMDISK) $(DIR_PKG)/utils/src/$(INIT) | $(DIR_BUILD)
	@echo BUILD BOOT $@
	@rm -rf $@
	@mkdir -p $@
	@cp $(KERNEL) $@
	@cp $(RAMDISK) $@
	@mkdir -p $@/bin
	@cp $(DIR_PKG)/utils/src/$(INIT) $@/bin
	@mkdir -p $@/efi
	@mkdir -p $@/grub
	$(if $(wildcard grub/$(PLATFORM).cfg),@cp -f grub/$(PLATFORM).cfg $@/grub/grub.cfg)

$(DIR_BUILDINITRD): $(INITRD_PKG) | $(DIR_BUILD)
	@echo BUILD INITRD $@
	@rm -rf $@
	@mkdir -p $@
	@for pkg in $(INITRD_PKG); do tar -xzf $$pkg -C $@ || exit 1; done
	@touch $@

$(DIR_BUILDROOT): $(INITRD_PKG) $(ROOT_PKG) $(LIB) $(DIR_BUILDSRC)/$(BUILDFILE) | $(DIR_BUILD)
	@echo BUILD ROOT $@
	@rm -rf $@
	@mkdir -p $@
	@for pkg in $(ROOT_PKG); do tar -xzf $$pkg -C $@ || exit 1; done
	@mkdir -p $@/data/pkg
	@touch $(addprefix $@/data/pkg/,$(basename $(notdir $(ROOT_PKG))))
	@mkdir -p $@/pkg
	@cp $(INITRD_PKG) $(ROOT_PKG) $@/pkg
	@mkdir -p $@/boot
	@mkdir -p $@/lib
	@cp $(LIB) $@/lib
	@cp -r $(DIR_BUILDSRC) $@/src
	@touch $@

$(DIR_BUILDSRC): | $(DIR_BUILD)
	@echo BUILD $@
	@mkdir -p $@

$(DIR_BUILDUEFI):
	@echo BUILD UEFI $@
	@mkdir -p $@
	@mkdir -p $@/EFI/BOOT

$(DIR_BUILDISO): $(KERNEL) $(RAMDISK) $(DIR_PKG)/utils/src/$(INIT) $(INITRD_PKG) $(ROOT_PKG)
	@echo ISO $@
	@rm -rf $@
	@mkdir -p $@/bin
	@mkdir -p $@/boot/grub
	@mkdir -p $@/pkg
	@cp $(KERNEL) $@
	@cp $(RAMDISK) $@
	@cp $(DIR_PKG)/utils/src/$(INIT) $@/bin
	@cp $(INITRD_PKG) $(ROOT_PKG) $@/pkg
	@mkdir -p $@/data/pkg
	@touch $(addprefix $@/data/pkg/,$(basename $(notdir $(ROOT_PKG))))
	@cp grub/$(PLATFORM).cfg $@/boot/grub/grub.cfg

$(KERNEL): $(DIR_PKG)/kernel/src/$(KERNEL)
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

BUILDDIRS=$(shell for dir in $(patsubst %/,%,$(addprefix $(DIR_BUILDINITRD)/,boot bin kernel $(patsubst $(DIR_PKG)/%/,data/%,$(sort $(dir $(INITRD_ALFI) $(INITRD_TOFFEE)))) $(addprefix data/,$(shell cd $(VOLUME_INITRD_DATA) && find * -type d)))); do while [ "$$dir" != . ]; do echo $$dir; dir=$$(dirname $$dir); done; done | sort -u)

$(DIR_BUILDSRC)/$(BUILDFILE): $(addprefix $(DIR_BUILDSRC)/,$(BUILDOBJ:.o=.s)) $(PKGDATA) | $(DIR_BUILDSRC)
	@echo BUILD $@
	@rm -rf $(DIR_BUILDSRC)/$(DIR_MK) $(DIR_BUILDSRC)/$(VOLUME_INITRD_DATA) $(DIR_BUILDSRC)/$(VOLUME_ROOT_DATA) $(DIR_BUILDSRC)/$(POP_GAME)
	@mkdir -p $(DIR_BUILDSRC)/$(DIR_MK)
	@cp $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KBIN) $(LD_FLAGS_KMOD))) $(DIR_BUILDSRC)/$(DIR_MK)
	@cp --parents $(PKGDATA) $(DIR_BUILDSRC)
	$(file >$@,# Generated by make from the rules.mk files)
	$(foreach object,$(sort $(BUILDOBJ)),$(file >>$@,asm -arch $(ARCH) -output $(object) $(object:.o=.s)))
	$(foreach step,$(BUILDSTEPS),$(file >>$@,$(subst |,$(SPACE),$(step))))
	$(file >>$@,cp $(DIR_PKG)/kernel/src/$(KERNEL) $(KERNEL))
	$(foreach dir,$(BUILDDIRS),$(file >>$@,mkdir $(dir)))
	$(file >>$@,cp $(KERNEL) $(DIR_BUILDINITRD)/boot)
	$(foreach bin,$(INITRD_BIN),$(file >>$@,cp $(bin) $(DIR_BUILDINITRD)/bin))
	$(foreach data,$(shell cd $(VOLUME_INITRD_DATA) && find * -type f),$(file >>$@,cp $(strip $(VOLUME_INITRD_DATA))/$(data) $(DIR_BUILDINITRD)/data/$(data)))
	$(foreach mq,$(INITRD_MQ),$(file >>$@,cp $(mq) $(DIR_BUILDINITRD)/data/mq/$(notdir $(mq))))
	$(foreach alfi,$(INITRD_ALFI),$(file >>$@,cp $(alfi) $(DIR_BUILDINITRD)/data/$(patsubst $(DIR_PKG)/%,%,$(alfi))))
	$(foreach toffee,$(INITRD_TOFFEE),$(file >>$@,cp $(toffee) $(DIR_BUILDINITRD)/data/$(patsubst $(DIR_PKG)/%,%,$(toffee))))
	$(file >>$@,cp $(MODULES_ARCH) $(DIR_BUILDINITRD)/data/mq/modules-arch.mq)
	$(foreach kernel,$(KMAP) $(KMOD),$(file >>$@,cp $(kernel) $(DIR_BUILDINITRD)/kernel))
	$(file >>$@,cpio -output $(RAMDISK) $(DIR_BUILDINITRD))
	$(file >>$@,mkdir $(DIR_BUILDPKG))
	$(foreach pkg,$(PKGNAMES),$(file >>$@,mkdir $(DIR_BUILDPKG)/$(pkg))$(foreach dir,$(call PKGDIRS,$(pkg)),$(file >>$@,mkdir $(DIR_BUILDPKG)/$(pkg)/$(dir)))$(foreach entry,$(PKG_$(pkg)),$(file >>$@,cp $(call PKGSOURCE,$(entry)) $(DIR_BUILDPKG)/$(pkg)/$(call PKGDEST,$(entry))))$(file >>$@,tar -output $(DIR_BUILDPKG)/$(pkg).tar $(addprefix $(DIR_BUILDPKG)/$(pkg)/,$(call PKGTOPS,$(pkg))))$(file >>$@,zip -output $(DIR_BUILDPKG)/$(pkg).pkg $(DIR_BUILDPKG)/$(pkg).tar)$(file >>$@,rm $(DIR_BUILDPKG)/$(pkg).tar))

$(KERNEL).iso: $(DIR_BUILDISO)
	@echo ISO $@
	@grub-mkrescue -o $@ $^ -- -volid FUDGE_MEDIA

$(DIR_INSTALL)/$(KERNEL): $(KERNEL)
	@echo INSTALL $@
	@install -m 644 $^ $@

$(DIR_INSTALL)/$(RAMDISK): $(RAMDISK)
	@echo INSTALL $@
	@install -m 644 $^ $@

$(DIR_INSTALL)/bin/$(INIT): $(DIR_PKG)/utils/src/$(INIT)
	@echo INSTALL $@
	@install -D -m 644 $^ $@
