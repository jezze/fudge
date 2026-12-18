$(M): $(O) $(L)
	@echo LD $@
	@$(LD) $(LD_FLAGS_KMOD) -o $@ $^

KMOD:=$(KMOD) $(M)
PKGFILES:=$(PKGFILES) $(addprefix kernel:,$(addsuffix :kernel,$(M) $(N)))
BUILDOBJ:=$(BUILDOBJ) $(O)
BUILDSTEPS:=$(BUILDSTEPS) $(subst $(SPACE),|,elflink -relocatable on -script $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KMOD))) -map $(strip $(N) $(O) $(L) $(M)))
KMAP:=$(KMAP) $(N)
OBJ:=$(OBJ) $(O)
DEP:=$(DEP) $(O:.o=.d)
