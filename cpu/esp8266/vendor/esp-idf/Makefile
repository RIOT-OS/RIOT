MODULE=esp_idf

DIRS += esp8266/source
DIRS += nvs_flash/src
DIRS += spi_flash
DIRS += util/src
DIRS += wpa_supplicant

ifneq (, $(filter esp_idf_heap, $(USEMODULE)))
    DIRS += heap/src
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
