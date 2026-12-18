ROOT_PKG:=\
    $(DIR_BUILDPKG)/asm.tar.gz \
    $(DIR_BUILDPKG)/browser.tar.gz \
    $(DIR_BUILDPKG)/gameboy.tar.gz \
    $(DIR_BUILDPKG)/nes.tar.gz \
    $(DIR_BUILDPKG)/pop.tar.gz \
    $(DIR_BUILDPKG)/snes.tar.gz \
    $(DIR_BUILDPKG)/volume-root.tar.gz \

ifneq ($(filter x86 x86_64 riscv32 riscv64 m68k arm,$(ARCH)),)
ROOT_PKG:=$(ROOT_PKG) $(DIR_BUILDPKG)/doom.tar.gz
endif
