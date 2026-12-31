PKG_NAME=esp32_sdk_mbedtls
PKG_URL=https://github.com/espressif/mbedtls.git
# v4.1.0
PKG_VERSION=ce3f3485a121c100f58f36d700cb35b060f6e866
PKG_LICENSE=Apache-2.0

include $(RIOTBASE)/pkg/pkg.mk

all:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR) -f $(RIOTBASE)/Makefile.base MODULE=$(PKG_NAME)
