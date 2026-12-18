# define the module that is build
MODULE = cpu

# add a list of subdirectories, that should also be build
DIRS = periph $(RIOTCPU)/cortexm_common $(RIOTCPU)/nrf5x_common vectors

ifneq (,$(filter nrf53_ipc,$(USEMODULE)))
  DIRS += ipc
endif

include $(RIOTBASE)/Makefile.base
