$(M): $(O) $(L)
	@echo LD $@
	@$(LD) $(LD_FLAGS_KMOD) -o $@ $^

KMOD:=$(KMOD) $(M)
BUILDOBJ:=$(BUILDOBJ) $(O)
BUILDSTEPS:=$(BUILDSTEPS) $(subst $(SPACE),|,elflink -relocatable on -script $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KMOD))) -map $(N) -output $(M) $(strip $(O) $(L)))
KMAP:=$(KMAP) $(N)
OBJ:=$(OBJ) $(O)
DEP:=$(DEP) $(O:.o=.d)
