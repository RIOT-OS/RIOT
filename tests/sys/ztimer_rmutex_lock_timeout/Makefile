include ../Makefile.sys_common

USEMODULE += ztimer_usec
USEMODULE += shell

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  ZTIMER_RMUTEX_LONG_TIMEOUT_US ?= 100000
endif

# timeout of the no-spin tests in microseconds, a lower priority thread must
# get the CPU and unlock the mutex within this time
ZTIMER_RMUTEX_LONG_TIMEOUT_US ?= 1000
CFLAGS += -DLONG_RMUTEX_TIMEOUT=$(ZTIMER_RMUTEX_LONG_TIMEOUT_US)

# microbit qemu failing currently
TEST_ON_CI_BLACKLIST += microbit

include $(RIOTBASE)/Makefile.include
