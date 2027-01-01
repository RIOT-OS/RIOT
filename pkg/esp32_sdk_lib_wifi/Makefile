PKG_NAME=esp32_sdk_lib_wifi
PKG_URL=https://github.com/espressif/esp32-wifi-lib
# version used by ESP-IDF v6.1.1
PKG_VERSION=ec08f0cee472c46e9e9c2c5f8180f74653e8c2dd
PKG_LICENSE=Apache-2.0

# only the libraries of the ESP32x SoC used are needed
PKG_SPARSE_PATHS = $(CPU_FAM)

include $(RIOTBASE)/pkg/pkg.mk

# there is nothing to compile
all:
