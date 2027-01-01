PKG_NAME=esp32_sdk_lib_coexist
PKG_URL=https://github.com/espressif/esp-coex-lib
# version used by ESP-IDF v6.1.1
PKG_VERSION=c758e7b56e0fa22177a0539796e1df59978dc322
PKG_LICENSE=Apache-2.0

# only the libraries of the ESP32x SoC used are needed
PKG_SPARSE_PATHS = $(CPU_FAM)

include $(RIOTBASE)/pkg/pkg.mk

# there is nothing to compile
all:
