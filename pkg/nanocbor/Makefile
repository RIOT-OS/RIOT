PKG_NAME    = nanocbor
PKG_URL     = https://github.com/bergzand/nanocbor
# master branch from December 23rd 2026
PKG_VERSION = e8553d821075deb0f1d87807f29736a464ae6497
PKG_LICENSE = CC0-1.0

include $(RIOTBASE)/pkg/pkg.mk

all:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR)/src -f $(RIOTBASE)/Makefile.base MODULE=$(PKG_NAME)
