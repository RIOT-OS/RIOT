# name of your application
APPLICATION = nimble_netcore

# the network core of the nRF5340
BOARD ?= nrf5340dk-net
BOARDS_SUPPORTED := nrf5340dk-net

# This has to be the absolute path to the RIOT base directory:
RIOTBASE ?= $(CURDIR)/../../../../..

# the NimBLE controller, the host runs on the application core
USEPKG += nimble
# the controller only, for the host on the application core
USEMODULE += nimble_transport_nrf53_ipc

# Comment this out to disable code in RIOT that does safety checking
# which is not needed in a production environment but helps in the
# development process:
DEVELHELP ?= 1

# Change this to 0 show compiler invocation lines by default:
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
