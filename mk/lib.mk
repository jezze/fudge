$(L): $(O)
	@echo AR $@
	@$(AR) $(AR_FLAGS) $@ $^

LIB:=$(LIB) $(L)
BUILDOBJ:=$(BUILDOBJ) $(O)
BUILDSTEPS:=$(BUILDSTEPS) $(subst $(SPACE),|,ar -create on $(strip $(O) $(L)))
OBJ:=$(OBJ) $(O)
DEP:=$(DEP) $(O:.o=.d)
