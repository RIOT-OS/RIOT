include ../Makefile.sys_common

USEMODULE += xtimer
USEMODULE += shell

# timeout of the no-spin tests in microseconds, a lower priority thread must
# get the CPU and unlock the mutex within this time
ifeq (1,$(TEST_TIMING_RELAXED))
  # e.g. native on a busy CI worker: switching to another thread may be
  # delayed by the host scheduler by a few milliseconds
  XTIMER_RMUTEX_LONG_TIMEOUT_US ?= 100000
endif
XTIMER_RMUTEX_LONG_TIMEOUT_US ?= 1000
CFLAGS += -DLONG_RMUTEX_TIMEOUT=$(XTIMER_RMUTEX_LONG_TIMEOUT_US)

# microbit qemu failing currently
TEST_ON_CI_BLACKLIST += microbit

include $(RIOTBASE)/Makefile.include
