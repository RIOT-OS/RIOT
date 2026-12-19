# define the module that is build (not strictly necessary)
MODULE = avr8_common

# add a list of subdirectories, that should also be build
DIRS = periph avr_libc_extra

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
