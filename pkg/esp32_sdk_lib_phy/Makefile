PKG_NAME=esp32_sdk_lib_phy
PKG_URL=https://github.com/espressif/esp-phy-lib
# version used by ESP-IDF v6.1.1
PKG_VERSION=20f1db053a0e6cb9f1c09d255c43bf42483041d0
PKG_LICENSE=Apache-2.0

# only the libraries of the ESP32x SoC used are needed
PKG_SPARSE_PATHS = $(CPU_FAM)

include $(RIOTBASE)/pkg/pkg.mk

# there is nothing to compile
all:
