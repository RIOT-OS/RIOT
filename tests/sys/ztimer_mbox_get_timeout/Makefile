include ../Makefile.sys_common

USEMODULE += ztimer_usec
USEMODULE += core_thread_flags
USEMODULE += core_mbox

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  ZTIMER_MBOX_MAX_WAKEUP_DELAY_US ?= 100000
  ZTIMER_MBOX_RACE_TIMEOUT_US ?= 100000
endif

# maximum accepted delay of waking up after a 10 ms timeout
ZTIMER_MBOX_MAX_WAKEUP_DELAY_US ?= 10000
# timeout of the race test, the high priority thread must run within it
ZTIMER_MBOX_RACE_TIMEOUT_US ?= 2000
CFLAGS += -DMAX_WAKEUP_DELAY_US=$(ZTIMER_MBOX_MAX_WAKEUP_DELAY_US)U
CFLAGS += -DRACE_TIMEOUT_US=$(ZTIMER_MBOX_RACE_TIMEOUT_US)U

include $(RIOTBASE)/Makefile.include
