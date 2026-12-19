# avoid clang warning in tests-ztimer/tests-ztimer-extend.c:141
ifeq (llvm,$(TOOLCHAIN))
  CFLAGS += -Wno-gnu-folding-constant
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
