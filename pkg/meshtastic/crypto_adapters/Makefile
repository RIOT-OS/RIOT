MODULE = crypto_adapters

SRCXX := $(wildcard $(CURDIR)/*.cpp)
SRC := $(wildcard $(CURDIR)/*.c)

FEATURES_OPTIONAL += periph_hwrng
USEMODULE += ztimer_msec
USEMODULE += ztimer_sec
USEMODULE += ztimer_usec

include $(RIOTBASE)/Makefile.base
