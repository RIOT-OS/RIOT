MODULE = esp_idf_wpa_supplicant

export ESP_IDF_WPA_SUPPLICANT_PATH = $(CURDIR)

DIRS += esp_supplicant
DIRS += port
DIRS += src/common
DIRS += src/crypto
DIRS += src/rsn_supp
DIRS += src/utils

ifneq (,$(filter esp_idf_wpa_supplicant_ap,$(USEMODULE)))
  DIRS += src/ap
endif
ifneq (,$(filter esp_idf_wpa_supplicant_eap_peer,$(USEMODULE)))
  DIRS += src/eap_peer
endif
ifneq (,$(filter esp_idf_wpa_supplicant_tls,$(USEMODULE)))
  DIRS += src/tls
endif

include $(RIOTBASE)/Makefile.base

ESP32_SDK_BIN = $(BINDIR)/$(MODULE)
