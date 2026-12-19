MODULE = esp_lcd

ifneq (,$(filter esp32 esp32s2 esp32s3,$(CPU_FAM)))
  SRC = esp_lcd_mcu.c
else
  SRC = esp_lcd_gpio.c
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
