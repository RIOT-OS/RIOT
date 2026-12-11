BOARD ?= nrf5340dk-net
RIOTBASE ?= $(CURDIR)/../../../..
include $(RIOTBASE)/tests/Makefile.tests_common

BOARD_WHITELIST := nrf5340dk-net

USEMODULE += nrf53_ipc
USEMODULE += core_thread_flags

include $(RIOTBASE)/Makefile.include
