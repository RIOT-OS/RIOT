PKG_NAME := mspdebug
PKG_URL := https://github.com/dlbeer/mspdebug
# master as of 2026-12-22
PKG_VERSION := e2b844219d9743c0a2719d3830be871806fd21a5
PKG_LICENSE := GPL-2.0-only

# manually set some RIOT env vars, so this Makefile can be called stand-alone
RIOTBASE ?= $(CURDIR)/../../..
RIOTTOOLS ?= $(CURDIR)/..

PKG_SOURCE_DIR = $(CURDIR)/bin
PKG_BUILD_OUT_OF_SOURCE = 0

include $(RIOTBASE)/pkg/pkg.mk

all: $(CURDIR)/mspdebug

$(CURDIR)/mspdebug: $(PKG_PREPARED)
# Start mspdebug build in a clean environment, so variables set by RIOT's build process
# for cross compiling a specific target platform are reset and mspdebug can
# be built cleanly for the native platform.
	env -i PATH="$(PATH)" TERM="$(TERM)" "$(MAKE)" -C "$(PKG_BUILD_DIR)"
	mv $(PKG_BUILD_DIR)/mspdebug .

clean::
	rm -f $(CURDIR)/mspdebug
