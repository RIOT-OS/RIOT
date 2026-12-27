---
title: "SUIT Hackathon: CoAP Image Server"
lastUpdated: 2019-03-19
---

## how it works

The following variables are defined in ```makefiles/suit.inc.mk```:

```
SUIT_COAP_BASEPATH ?= firmware/$(APPLICATION)/$(BOARD)
SUIT_COAP_SERVER ?= localhost
SUIT_COAP_ROOT ?= coap://$(SUIT_COAP_SERVER)/$(SUIT_COAP_BASEPATH)
SUIT_COAP_FSROOT ?= $(RIOTBASE)/coaproot
```

All files (both slot binaries, both manifests, copies of manifests with "latest" instead of $APP_VER in riotboot build) are copied into the folder ```$(SUIT_COAP_FSROOT)/$(SUIT_COAP_BASEPATH)```.
The manifests contain URLs to ```$(SUIT_COAP_ROOT)/*``` and are signed that way.

The whole tree under ```$(SUIT_COAP_FSROOT)``` is expected to be served via CoAP under ```$(SUIT_COAP_ROOT)```.
This can be done by e.g., "aiocoap-fileserver $(SUIT_COAP_FSROOT)".
