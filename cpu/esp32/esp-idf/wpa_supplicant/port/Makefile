MODULE = esp_idf_wpa_supplicant_port

# source file list to be compiled as configured in component.mk
ESP32_SDK_SRC += components/wpa_supplicant/port/os_xtensa.c
ESP32_SDK_SRC += components/wpa_supplicant/port/eloop.c

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(ESP_IDF_WPA_SUPPLICANT_PATH)/esp_idf_wpa_supplicant.mk
