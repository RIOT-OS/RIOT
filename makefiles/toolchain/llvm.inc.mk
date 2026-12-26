LLVMPREFIX ?= llvm-
# Apple XCode doesn't prefix its tools with llvm-, but manually installed LLVM
# on OSX might have the llvm- prefix, we can't simply test against uname -s.
# Test if llvm-ar exists
ifeq (,$(shell command -v $(LLVMPREFIX)ar 2>/dev/null))
  # fall back to system tools
  LLVMPREFIX :=
endif
CC          = clang
CXX         = clang++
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

# Include directories from gcc
#   $1: language <c|c++>
#
#   `realpath` is used instead of `abspath` to support Mingw32 which has issues
#   with windows formatted gcc directories
#
# CFLAGS_CPU is used to get the correct multilib include header.
# GCC_SPECS contains GCC spec files that add include directories (e.g. the
# ones of picolibc), as clang does not support spec files.
gcc_include_dirs = $(realpath \
    $(shell $(PREFIX)g++ $(CFLAGS_CPU) $(GCC_SPECS) -v -x $1 -E /dev/null 2>&1 | \
        sed \
        -e '1,/\#include <...> search starts here:/d' \
        -e '/End of search list./,$$d' \
        -e 's/^ *//')\
)

ifneq (,$(TARGET_ARCH))
  TARGET_ARCH_LLVM ?= $(TARGET_ARCH)
  ifeq (,$(CFLAGS_CPU))
    $(error CFLAGS_CPU must have been defined to use `llvm`.)
  endif

  # Tell clang to cross compile
  CFLAGS     += -target $(TARGET_ARCH_LLVM)
  CXXFLAGS   += -target $(TARGET_ARCH_LLVM)
  # We currently don't use LLVM for linking (see comment above).
  # LINKFLAGS  += -target $(TARGET_ARCH_LLVM)

  # Clang on Linux uses GCC's C and C++ headers and libstdc++ (installed with GCC)

  # Extract include directories from GCC
  GCC_C_INCLUDE_DIRS   = $(call gcc_include_dirs,c)
  GCC_CXX_INCLUDE_DIRS = $(call gcc_include_dirs,c++)

  # Not all of these directories are usable with clang:
  # - GCC's own headers in <prefix>/lib/gcc/<target>/<version>/include{,-fixed}
  #   (e.g. arm_acle.h or stdatomic.h) use GCC builtins unknown to (or different
  #   in) clang. They are replaced by clang's own builtin headers, which would
  #   not be found at all otherwise, as newlib adds -nostdinc. For C++ these
  #   have to come after the libstdc++ headers, as they rely on #include_next.
  # - With picolibc, the toolchain's own newlib headers (if installed) come
  #   after the picolibc ones. GCC never reaches them for e.g. stdatomic.h, but
  #   clang's builtin headers #include_next them. Their location differs
  #   between distros, so they are detected by content.
  _clang_resource_dir = $(realpath $(shell $(CC) -print-resource-dir 2>/dev/null)/include)
  CLANG_RESOURCE_INCLUDE_DIR = $(call memoized,CLANG_RESOURCE_INCLUDE_DIR,$(_clang_resource_dir))
  _gcc_dirs     = $(foreach d,$1,$(if $(findstring /lib/gcc/,$d),$d))
  _is_newlib_dir = $(and $(wildcard $1/_newlib_version.h),$(if $(wildcard $1/picolibc.h),,$1))
  _newlib_dirs  = $(foreach d,$1,$(call _is_newlib_dir,$d))
  _drop_dirs    = $(call _gcc_dirs,$1) \
                  $(if $(filter -specs=picolibc.specs,$(GCC_SPECS)),$(call _newlib_dirs,$1))
  _libc_dirs    = $(filter-out $(call _drop_dirs,$1),$1)
  _cxx_dirs     = $(foreach d,$1,$(if $(findstring /c++/,$d),$d))
  _non_cxx_dirs = $(foreach d,$(call _libc_dirs,$1),$(if $(findstring /c++/,$d),,$d))

  GCC_C_INCLUDES   = $(addprefix -isystem ,$(CLANG_RESOURCE_INCLUDE_DIR) \
                                           $(call _libc_dirs,$(GCC_C_INCLUDE_DIRS)))
  GCC_CXX_INCLUDES = $(addprefix -isystem ,$(call _cxx_dirs,$(GCC_CXX_INCLUDE_DIRS)) \
                                           $(CLANG_RESOURCE_INCLUDE_DIR) \
                                           $(call _non_cxx_dirs,$(GCC_CXX_INCLUDE_DIRS)))

  INCLUDES    += $(GCC_C_INCLUDES)
  CXXINCLUDES += $(GCC_CXX_INCLUDES)
endif

# For bare metal targets the performance penalty of atomic operations being
# implemented with library calls is totally insignificant. In case LTO is
# is enabled, the overhead compared to manually disabling interrupts is fully
# optimized out (unless atomic operations could be grouped together to a single
# critical section). So there is - in our use case - no value in having the
# warning
CFLAGS += -Wno-atomic-alignment

# For compatibility with older clang versions we also disable warnings on
# unsupported warning flags:
CFLAGS += -Wno-unknown-warning-option

# Designated initializers make the code much more readable and are part
# of the C standard since C99. C++ with C++20 finally caught up.
# Until we switch to that C++ version, let's disable the annoying
# warning rather than reducing the code quality for the sake of
# strict C++ compatibility of our headers.
CXXEXFLAGS += -Wno-c99-designator

OPTIONAL_CFLAGS_BLACKLIST += -fno-delete-null-pointer-checks
OPTIONAL_CFLAGS_BLACKLIST += -Wformat-overflow
OPTIONAL_CFLAGS_BLACKLIST += -Wformat-truncation

# Parse only the major version of LLVM
LLVM_VERSION := $(firstword $(subst ., ,$(shell command -v $(CC) > /dev/null && $(CC) -dumpversion)))

# Provide a minimal standalone compiler + linker invocation for testing flags
LINKTEST = LC_ALL=C $(LINK) $(RIOTTOOLS)/testprogs/minimal_linkable.c -o /dev/null -lc
# Note: Even with LLVM (which does not support -specs=), we still use GCC for linking.
#       So we provide the specs anyways.
ifneq (,$(filter picolibc,$(FEATURES_USED)))
  LINKTEST += -specs=picolibc.specs
endif
