include $(DIR_LIB)/abi/rules.mk
include $(DIR_LIB)/binary/rules.mk
include $(DIR_LIB)/compression/rules.mk
include $(DIR_LIB)/disk/rules.mk
include $(DIR_LIB)/font/rules.mk
include $(DIR_LIB)/fudge/rules.mk
include $(DIR_LIB)/hash/rules.mk
include $(DIR_LIB)/image/rules.mk
ifneq ($(filter x86 x86_64,$(ARCH)),)
include $(DIR_LIB)/math/rules.mk
endif
include $(DIR_LIB)/$(PLATFORM)/rules.mk
include $(DIR_LIB)/net/rules.mk
include $(DIR_LIB)/socket/rules.mk
include $(DIR_LIB)/ssl/rules.mk
ifeq ($(TARGET),i386-tcc)
include $(DIR_LIB)/tcc/rules.mk
endif
