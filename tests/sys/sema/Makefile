include ../Makefile.sys_common

USEMODULE += sema
USEMODULE += sema_deprecated

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  SEMA_TIMEOUT_US ?= 100000
endif

# timeout of the timed waits in microseconds, a lower priority thread must get
# the CPU and post the semaphore within this time
SEMA_TIMEOUT_US ?= 1000
CFLAGS += -DTEST_TIME_US=$(SEMA_TIMEOUT_US)

include $(RIOTBASE)/Makefile.include
