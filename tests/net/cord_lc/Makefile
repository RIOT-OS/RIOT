include ../Makefile.net_common

USEMODULE += auto_init_gnrc_netif
USEMODULE += cord_lc
USEMODULE += embunit
USEMODULE += gnrc_ipv6_default
USEMODULE += netdev_default

include $(RIOTBASE)/Makefile.include

ifneq (,$(filter native native32 native64,$(BOARD)))
test: PORT=
$(call target-export-variables,test,PORT)
endif
