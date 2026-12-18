MODULE = cpu

DIRS = $(RIOTCPU)/cortexm_common periph

ifneq (,$(filter pio_i2c,$(USEMODULE)))
  DIRS += pio/i2c
endif

ifeq (,$(filter core_smp,$(USEMODULE)))
  SRC := $(filter-out smp.c,$(wildcard *.c))
endif

include $(RIOTBASE)/Makefile.base
