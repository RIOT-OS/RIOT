# Ensure minimal size by default
DEVELHELP ?= 0

include ../Makefile.pkg_common

USEPKG += tflite-micro

USEMODULE += mnist
EXTERNAL_MODULE_DIRS += external_modules

# As there is an 'Kconfig' we want to explicitly disable Kconfig by setting
# the variable to empty
SHOULD_RUN_KCONFIG ?=

include $(RIOTBASE)/Makefile.include
