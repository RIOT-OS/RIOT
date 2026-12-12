include ../Makefile.sys_common

USEMODULE += fmt
USEMODULE += posix_semaphore
USEMODULE += ztimer64_usec

# microbit qemu failing currently
TEST_ON_CI_BLACKLIST += microbit

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  POSIX_SEMAPHORE_TIMEOUT_MARGIN_US ?= 10000
endif

# allowed margin in us for waiting longer than the 1 s timeout
POSIX_SEMAPHORE_TIMEOUT_MARGIN_US ?= 1000
CFLAGS += -DTEST4_TIMEOUT_EXCEEDED_MARGIN=$(POSIX_SEMAPHORE_TIMEOUT_MARGIN_US)

include $(RIOTBASE)/Makefile.include
