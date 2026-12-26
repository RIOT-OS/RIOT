# define the module that is built
MODULE = cpu

# add a list of subdirectories that should also be built
DIRS += $(RIOTCPU)/cortexm_common

ifeq (,$(filter core_smp,$(USEMODULE)))
  SRC := $(filter-out smp.c,$(wildcard *.c))
endif

include $(RIOTBASE)/Makefile.base
