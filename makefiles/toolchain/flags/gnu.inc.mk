# GCC and its flags. These are provided regardless of the selected TOOLCHAIN,
# e.g. to generate compile commands for GCC while building with LLVM.
CC_gnu  = $(PREFIX)gcc
CXX_gnu = $(PREFIX)g++

# Major version of GCC. GCC_VERSION is only set when compiling with GCC.
_GCC_VERSION := $(firstword $(subst ., ,$(shell command -v $(CC_gnu) > /dev/null && $(CC_gnu) -dumpversion)))

# -fmacro-prefix-map requires GCC 8
ifneq (1,$(call version_is_greater_or_equal,$(_GCC_VERSION),8))
  OPTIONAL_CFLAGS_BLACKLIST_gnu += -fmacro-prefix-map=$(RIOTBASE)/=
  OPTIONAL_CFLAGS_BLACKLIST_gnu += -fdebug-prefix-map=$(RIOTBASE)/=
endif

# GCC does not warn about documentation (yet)
OPTIONAL_CFLAGS_BLACKLIST_gnu += -Wdocumentation -Wno-error=documentation -Wno-documentation-deprecated-sync

# Data address spaces starts at zero for all supported architectures. This fixes
# compilation at least on MSP430 and AVR.
# See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=105523
ifneq (,$(filter $(_GCC_VERSION),12 13))
  CFLAGS_gnu += --param=min-pagesize=0
endif
