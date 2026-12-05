PKG_NAME=micro-ecc
PKG_URL=https://github.com/kmackay/micro-ecc.git
# v2.1, https://github.com/kmackay/micro-ecc/releases/tag/v2.1
PKG_VERSION=180c3b8e318209d279a6b65d7fb907c1588fd9ee
PKG_LICENSE=BSD-2-Clause

include $(RIOTBASE)/pkg/pkg.mk

# With LLVM register allocation fails. We can tell LLVM to spend more time
# on trying to allocate registers using the following snippet:
ifeq (llvm,$(TOOLCHAIN))
  CFLAGS += -mllvm -exhaustive-register-search
endif

all:
	$(QQ)"$(MAKE)" -C $(PKG_SOURCE_DIR) -f $(RIOTBASE)/Makefile.base
