include ../Makefile.sys_common

USEMODULE += xtimer

# High load on CI can skew the timing, but we want to avoid failed tests.
ifeq (1,$(TEST_TIMING_RELAXED))
  XTIMER_PERIODIC_WAKEUP_MAX_DELAY_US ?= 20000
endif

# maximum accepted delay of a wake up in us
XTIMER_PERIODIC_WAKEUP_MAX_DELAY_US ?= 1000
CFLAGS += -DMAX_DELAY_US=$(XTIMER_PERIODIC_WAKEUP_MAX_DELAY_US)

# stm32f030f4-demo doesn't have enough RAM to run the test
# so we reduce the stack size for every thread
ifneq (,$(filter stm32f030f4-demo,$(BOARD)))
  CFLAGS += -DTHREAD_STACKSIZE_DEFAULT=512
endif

# microbit qemu failing currently
TEST_ON_CI_BLACKLIST += microbit

include $(RIOTBASE)/Makefile.include
