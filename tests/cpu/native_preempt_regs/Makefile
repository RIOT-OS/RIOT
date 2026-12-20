include ../Makefile.cpu_common

USEMODULE += ztimer_usec
USEMODULE += ztimer_msec

# This test only makes sense to run on x86/x64. `OS_ARCH` is not known until
# the main `Makefile.include` is added, but at that point the board support has
# to be set already.
_UNAME := $(shell uname -m -s)
_OS_ARCH = $(word 2, $(_UNAME))

# This is a bit of a hack because there is no mechanism (yet) to distinguish
# on which host the `native` board is running.
ifneq (,$(filter i386 i486 i586 i686 x86_64 amd64,$(_OS_ARCH)))
  BOARDS_SUPPORTED := native32 native64
else
  BOARDS_UNSUPPORTED := native32 native64
  FEATURES_REQUIRED += cpu_native
endif

# the test uses SSE registers, which are not enabled by default for i386
ifeq (native32,$(BOARD))
  CFLAGS += -msse2
endif

include $(RIOTBASE)/Makefile.include
