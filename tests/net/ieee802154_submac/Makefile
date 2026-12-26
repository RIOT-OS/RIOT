include ../Makefile.net_common

USEMODULE += od
USEMODULE += shell
USEMODULE += shell_cmds_default
USEMODULE += ps
USEMODULE += event_thread
USEMODULE += netdev_default
USEMODULE += luid
USEMODULE += l2util
USEMODULE += eui_provider
USEMODULE += ieee802154
USEMODULE += ieee802154_submac
USEMODULE += ztimer_usec
USEMODULE += ztimer_msec

ifneq (,$(filter native native32 native64,$(BOARD)))
  USE_ZEP = 1
  USEMODULE += socket_zep
else
  # on non-native boards, we need to bump the stack of the event threads
  CFLAGS += -DEVENT_THREAD_STACKSIZE_DEFAULT=1024
endif

# the test script receives the frames of socket_zep
TEST_ON_CI_WHITELIST += native32 native64

include $(RIOTBASE)/Makefile.include

ifneq (,$(filter bhp,$(USEMODULE)))
  USEMODULE += bhp_event
endif

include $(RIOTMAKE)/default-radio-settings.inc.mk
