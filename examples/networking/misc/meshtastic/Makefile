# name of your application
APPLICATION = meshtastic

# Use the ST B-L072Z-LRWAN1 board by default:
BOARD ?= b-l072z-lrwan1
#BOARD ?= adafruit-feather-nrf52840-sense

# This has to be the absolute path to the RIOT base directory:
RIOTBASE ?= $(CURDIR)/../../../..

USEPKG += meshtastic

FEATURES_REQUIRED += cpp # basic C++ support
FEATURES_REQUIRED += libstdcpp # libstdc++ support (for #include <cstdio>)
ifneq ($(BOARD),native64)
  FEATURES_REQUIRED += periph_eeprom
else
  CFLAGS += -DNATIVE
endif

USEMODULE += cpp_new_delete

# include radio auto-init if the BOARD is not native (for testing purposes)
# ifneq ($(BOARD),native)
#   USEMODULE += auto_init_radiolib
# endif

USEMODULE += shell
USEMODULE += shell_cmds_default
USEMODULE += printf_float
USEMODULE += radiolib_sx127x
USEMODULE += ztimer_msec
USEMODULE += ztimer_sec


# The shell commands use the cryptography of meshtastic
# CFLAGS += -DTHREAD_STACKSIZE_DEFAULT=4096
CFLAGS += -DTHREAD_STACKSIZE_MAIN=\(4*THREAD_STACKSIZE_DEFAULT\)

# Comment this out to disable code in RIOT that does safety checking
# which is not needed in a production environment but helps in the
# development process:
DEVELHELP ?= 1

# Change this to 0 show compiler invocation lines by default:
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
