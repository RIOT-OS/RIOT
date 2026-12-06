MODULE = crypto_adapters

SRCXX := $(wildcard $(CURDIR)/*.cpp)
SRC := $(wildcard $(CURDIR)/*.c)

FEATURES_OPTIONAL += periph_hwrng
USEMODULE += ztimer_msec
USEMODULE += ztimer_sec

include $(RIOTBASE)/Makefile.base
