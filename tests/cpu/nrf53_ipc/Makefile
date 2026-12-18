BOARD ?= nrf5340dk-app
include ../Makefile.cpu_common

BOARDS_SUPPORTED := nrf5340dk-app

# the application of the network core, flashed by `make flash`
NETCORE_APP ?= $(CURDIR)/netcore

USEMODULE += nrf53_ipc
USEMODULE += core_thread_flags
USEMODULE += random
USEMODULE += ztimer_usec

include $(RIOTBASE)/Makefile.include
