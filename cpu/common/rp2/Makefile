# code shared by the RP2040 and the RP2350
MODULE = cpu_common_rp2

# reset into the ROM bootloader via USB
ifneq (,$(filter usb_board_reset,$(USEMODULE)))
  SRC += usb_reset.c
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTMAKE)/periph.mk
