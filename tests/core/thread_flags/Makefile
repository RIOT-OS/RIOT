include ../Makefile.core_common

USEMODULE += core_thread_flags
USEMODULE += xtimer

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  THREAD_FLAGS_THRESHOLD_US ?= 5000
endif

# maximum accepted delay of the 100 ms timeout in microseconds
THREAD_FLAGS_THRESHOLD_US ?= 500
CFLAGS += -DTF_THRESHOLD_US=$(THREAD_FLAGS_THRESHOLD_US)U

# microbit qemu timing is off
TEST_ON_CI_BLACKLIST += microbit

include $(RIOTBASE)/Makefile.include
