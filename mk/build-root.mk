ROOT_PKG:=\
    $(DIR_BUILDPKG)/asm.pkg \
    $(DIR_BUILDPKG)/browser.pkg \
    $(DIR_BUILDPKG)/gameboy.pkg \
    $(DIR_BUILDPKG)/nes.pkg \
    $(DIR_BUILDPKG)/pop.pkg \
    $(DIR_BUILDPKG)/snes.pkg \
    $(DIR_BUILDPKG)/volume-root.pkg \

ifneq ($(filter x86 x86_64 riscv32 riscv64 m68k arm,$(ARCH)),)
ROOT_PKG:=$(ROOT_PKG) $(DIR_BUILDPKG)/doom.pkg
endif
