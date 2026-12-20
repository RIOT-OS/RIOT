MODULE = esp_idf_wpa_supplicant_esp_supplicant

# source file list to be compiled as configured in component.mk
ESP32_SDK_SRC = \
  components/wpa_supplicant/esp_supplicant/src/esp_common.c \
  components/wpa_supplicant/esp_supplicant/src/esp_eap_client.c \
  components/wpa_supplicant/esp_supplicant/src/esp_hostap.c \
  components/wpa_supplicant/esp_supplicant/src/esp_owe.c \
  components/wpa_supplicant/esp_supplicant/src/esp_wpa2_api_port.c \
  components/wpa_supplicant/esp_supplicant/src/esp_wpa3.c \
  components/wpa_supplicant/esp_supplicant/src/esp_wpa_main.c \
  components/wpa_supplicant/esp_supplicant/src/esp_wpas_glue.c \
  components/wpa_supplicant/esp_supplicant/src/esp_wps.c \
  #

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(ESP_IDF_WPA_SUPPLICANT_PATH)/esp_idf_wpa_supplicant.mk
