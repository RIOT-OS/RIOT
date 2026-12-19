SRCS := usbus.c
SRCS += usbus_hdrs.c

ifneq (,$(filter usbus_cdc_ecm,$(USEMODULE)))
    DIRS += cdc/ecm
endif
ifneq (,$(filter usbus_cdc_acm,$(USEMODULE)))
    DIRS += cdc/acm
endif
ifneq (,$(filter usbus_dfu,$(USEMODULE)))
    DIRS += dfu/
endif
ifneq (,$(filter usbus_hid,$(USEMODULE)))
    DIRS += hid
endif
ifneq (,$(filter usbus_msc,$(USEMODULE)))
    DIRS += msc
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
