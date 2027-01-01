APPLICATION = ud3tn

BOARD ?= native
RIOTBASE ?= $(CURDIR)/../../../..

USEPKG += ud3tn

#USEMODULE += ud3tn_aap2

USEMODULE += auto_init_gnrc_netif
USEMODULE += shell
USEMODULE += shell_cmds_default
USEMODULE += ps
USEMODULE += netdev_default
USEMODULE += netstats_l2
USEMODULE += netstats_rpl
USEMODULE += netstats_ipv6

CFLAGS += -DISR_STACKSIZE=2048
CFLAGS += -DCONFIG_GNRC_TCP_RCV_BUFFERS=8
CFLAGS += -DCONFIG_GNRC_TCP_MSL_MS=2000
CFLAGS += -DSTDIO_RX_BUFSIZE=256

DEVELHELP ?= 1

ifeq ($(BOARD),esp32-wroom-32)
  CFLAGS += -DESP_WIFI_SSID=\"\"
  CFLAGS += -DESP_WIFI_PASS=\"\"
  USEMODULE += esp_wifi
endif

include $(RIOTBASE)/Makefile.include
