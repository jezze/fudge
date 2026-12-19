ifeq ($(TARGET),i386-tcc)
L:=\
    $(L) \
    $(DIR_LIB)/tcc/tcc.a \

endif
$(B): $(O) $(L)
	@echo LD $@
	@$(LD) $(LD_FLAGS_KBIN) -o $@ $^

KBIN:=$(KBIN) $(B)
BUILDOBJ:=$(BUILDOBJ) $(O)
BUILDSTEPS:=$(BUILDSTEPS) $(subst $(SPACE),|,elflink -script $(patsubst -T%,%,$(filter -T%,$(LD_FLAGS_KBIN))) -map $(N) -output $(B) $(strip $(O) $(L)))
KMAP:=$(KMAP) $(N)
OBJ:=$(OBJ) $(O)
DEP:=$(DEP) $(O:.o=.d)
