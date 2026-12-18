ifeq ($(TARGET),i386-tcc)
L:=\
    $(L) \
    $(DIR_LIB)/tcc/tcc.a \

endif
$(B): $(O) $(L)
	@echo LD $@
	@$(LD) $(LD_FLAGS_KBIN) -o $@ $^

KBIN:=$(KBIN) $(B)
PKGFILES:=$(PKGFILES) $(addprefix kernel:,$(addsuffix :boot,$(B)) $(addsuffix :kernel,$(N)))
BUILDOBJ:=$(BUILDOBJ) $(O)
BUILDSTEPS:=$(BUILDSTEPS) $(subst $(SPACE),|,elflink -script $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KBIN))) -map $(strip $(N) $(O) $(L) $(B)))
KMAP:=$(KMAP) $(N)
OBJ:=$(OBJ) $(O)
DEP:=$(DEP) $(O:.o=.d)
