# define the module that is built
MODULE = cpu

# add a list of subdirectories, that should also be built
DIRS += $(RIOTCPU)/riscv_common
DIRS += periph

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
