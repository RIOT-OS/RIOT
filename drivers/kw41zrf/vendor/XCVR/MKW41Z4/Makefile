MODULE = mcux_xcvr_mkw41z

# This vendor code expects all the vendor headers to also be in the include path.
# These include paths are only added when building this particular directory and
# should not be available to the rest of the system.
INCLUDES += -I$(RIOTBASE)/drivers/kw41zrf/vendor/OSAbstraction/Interface

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
