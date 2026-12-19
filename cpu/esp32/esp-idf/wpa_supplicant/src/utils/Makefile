MODULE = esp_idf_wpa_supplicant_utils

# source file list to be compiled as configured in component.mk
ESP32_SDK_SRC = \
  components/wpa_supplicant/src/utils/base64.c \
  components/wpa_supplicant/src/utils/bitfield.c \
  components/wpa_supplicant/src/utils/common.c \
  components/wpa_supplicant/src/utils/ext_password.c \
  components/wpa_supplicant/src/utils/json.c \
  components/wpa_supplicant/src/utils/uuid.c \
  components/wpa_supplicant/src/utils/wpabuf.c \
  components/wpa_supplicant/src/utils/wpa_debug.c \
  #

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(ESP_IDF_WPA_SUPPLICANT_PATH)/esp_idf_wpa_supplicant.mk
