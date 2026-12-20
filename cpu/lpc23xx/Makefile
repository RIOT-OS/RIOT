MODULE =cpu

include $(RIOTCPU)/$(CPU)/Makefile.include

DIRS = $(RIOTCPU)/arm7_common periph

ifneq (,$(filter mci,$(USEMODULE)))
	DIRS += mci
endif
ifneq (,$(filter i2c,$(USEMODULE)))
	DIRS += i2c
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
