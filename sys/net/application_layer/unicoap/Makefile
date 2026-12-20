ifneq (,$(filter unicoap_driver_rfc7252_common_pdu,$(USEMODULE)))
  DIRS += drivers/rfc7252/common/pdu
endif
ifneq (,$(filter unicoap_driver_rfc7252_common_messaging,$(USEMODULE)))
  DIRS += drivers/rfc7252/common/messaging
endif
ifneq (,$(filter unicoap_driver_udp,$(USEMODULE)))
  DIRS += drivers/rfc7252/udp
endif
ifneq (,$(filter unicoap_driver_dtls,$(USEMODULE)))
  DIRS += drivers/rfc7252/dtls
endif
ifneq (,$(filter unicoap_driver_slipmux,$(USEMODULE)))
  DIRS += drivers/rfc7252/slipmux
endif

# MARK: unicoap_driver_extension_point

ifneq (,$(filter unicoap_server,$(USEMODULE)))
  DIRS += server
endif

ifneq (,$(filter unicoap_client,$(USEMODULE)))
  DIRS += client
endif

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(RIOTBASE)/Makefile.base
