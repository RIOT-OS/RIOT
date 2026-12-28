LLVMPREFIX ?= llvm-
# Apple XCode doesn't prefix its tools with llvm-, but manually installed LLVM
# on OSX might have the llvm- prefix, we can't simply test against uname -s.
# Test if llvm-ar exists
ifeq (,$(shell command -v $(LLVMPREFIX)ar 2>/dev/null))
  # fall back to system tools
  LLVMPREFIX :=
endif
TOOLCHAIN_FAMILY := llvm
CC          = $(CC_llvm)
CXX         = $(CXX_llvm)
CCAS       ?= $(CC)
# llvm-as assembles LLVM IR, not target assembly: use GNU as for *.s files
AS          = $(PREFIX)as
AR          = $(LLVMPREFIX)ar
NM          = $(LLVMPREFIX)nm
# LLVM does have a linker, however, it is not entirely
# compatible with GCC. For instance spec files as used in
# `makefiles/libc/newlib.mk` are not supported. Therefore
# we just use GCC for now.
LINK        = $(PREFIX)gcc
LINKXX      = $(PREFIX)g++
# objcopy does not have a clear substitute in LLVM, use GNU binutils
# OBJCOPY   = $(LLVMPREFIX)objcopy
_OBJCOPY    := $(shell command -v $(PREFIX)objcopy || command -v gobjcopy || command -v objcopy)
OBJCOPY    ?= $(_OBJCOPY)
ifeq ($(OBJCOPY),)
  $(warning objcopy not found. Hex file will not be created.)
  OBJCOPY     = true
endif
# Default to the native (g)objdump, helps when using toolchain from docker
_OBJDUMP    := $(or $(shell command -v $(LLVMPREFIX)objdump || command -v gobjdump),objdump)
OBJDUMP     ?= $(_OBJDUMP)
SIZE        = $(LLVMPREFIX)size
# LLVM lacks a binutils strip tool as well...
#export STRIP      = $(LLVMPREFIX)strip
# We use GDB for debugging for now, maybe LLDB will be supported in the future.
include $(RIOTMAKE)/tools/gdb.inc.mk

ifneq (,$(TARGET_ARCH))
  ifeq (,$(CFLAGS_CPU))
    $(error CFLAGS_CPU must have been defined to use `llvm`.)
  endif
endif

# Parse only the major version of LLVM
LLVM_VERSION := $(firstword $(subst ., ,$(shell command -v $(CC) > /dev/null && $(CC) -dumpversion)))

# Provide a minimal standalone compiler + linker invocation for testing flags
LINKTEST = LC_ALL=C $(LINK) $(RIOTTOOLS)/testprogs/minimal_linkable.c -o /dev/null -lc
# Note: Even with LLVM (which does not support -specs=), we still use GCC for linking.
#       So we provide the specs anyways.
ifneq (,$(filter picolibc,$(FEATURES_USED)))
  LINKTEST += -specs=picolibc.specs
endif
