MODULE = esp_idf_usb

# source files to be compiled for this module
ESP32_SDK_SRC = \
  components/hal/usb_dwc_hal.c \
  components/hal/usb_wrap_hal.c \
  components/soc/$(CPU_FAM)/usb_dwc_periph.c \
  components/usb/usb_phy.c \
  #

ifeq (esp32s3,$(CPU_FAM))
  ESP32_SDK_SRC += components/hal/usb_serial_jtag_hal.c
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base

ESP32_SDK_BIN = $(BINDIR)/$(MODULE)

include ../esp_idf.mk
include ../esp_idf_cflags.mk
