include ../Makefile.sys_common

FORCE_ASSERTS = 1
USEMODULE += event
USEMODULE += ztimer_usec ztimer_msec
USEMODULE += core_thread_flags

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  EVENT_WAIT_TIMEOUT_MS ?= 200
endif

# timeout of the event thread in milliseconds, all waiting times of the test
# are derived from it
EVENT_WAIT_TIMEOUT_MS ?= 50
CFLAGS += -DEV_TIMEOUT_MS=$(EVENT_WAIT_TIMEOUT_MS)U

# stm32f030f4-demo doesn't have enough RAM to run the test
# so we reduce the stack size for every thread
ifneq (,$(filter stm32f030f4-demo,$(BOARD)))
  CFLAGS += -DTHREAD_STACKSIZE_DEFAULT=512
endif

# microbit qemu lacks rtt
TEST_ON_CI_BLACKLIST += microbit

include $(RIOTBASE)/Makefile.include
