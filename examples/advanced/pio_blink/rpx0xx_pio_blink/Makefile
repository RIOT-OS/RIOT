# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
include $(RIOTCPU)/rpx0xx/pio/pio.inc.mk

# The .pio files are compiled into headers which are included by 'blink.c' and
# not by an user application.
CFLAGS += -I$(BINDIR)/$(MODULE)

# Force generation of not existing pio header file
blink.c: $(BINDIR)/$(MODULE)/blink.pio.h
