ifneq (,$(filter suit_transport_%,$(USEMODULE)))
  DIRS += transport
endif

ifneq (,$(filter suit_storage_%,$(USEMODULE)))
  DIRS += storage
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
