PKG_NAME    = coremark
PKG_URL     = https://github.com/eembc/coremark
# master from 2025-05-01
PKG_VERSION = 1f483d5b8316753a742cbf5590caf5bd0a4e4777
PKG_LICENSE = Apache-2.0

include $(RIOTBASE)/pkg/pkg.mk

ifeq (llvm,$(TOOLCHAIN))
  CFLAGS += -Wno-strict-prototypes
endif

all:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR) -f $(CURDIR)/Makefile.$(PKG_NAME)
