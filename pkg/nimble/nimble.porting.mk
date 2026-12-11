ifneq (,$(filter mynewt-core,$(USEMODULE)))
  SRC = nimble_port.c
else ifeq (,$(filter nrf51 nrf52 nrf53,$(CPU_FAM)))
  # hal_timer.c does only compile for nRF5x MCUs
  IGNORE := hal_timer.c
  SRC := $(filter-out $(IGNORE),$(wildcard *.c))
else ifeq (,$(filter nimble_controller,$(USEMODULE)))
  # hal_timer.c is only for the controller, on the other core of an nRF5340
  IGNORE := hal_timer.c
  SRC := $(filter-out $(IGNORE),$(wildcard *.c))
endif

include $(RIOTBASE)/Makefile.base
