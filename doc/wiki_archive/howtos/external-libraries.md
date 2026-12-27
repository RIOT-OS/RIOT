---
title: External Libraries
lastUpdated: 2017-08-11
---

RIOT supports the integration of external libraries. These libraries can be used as BSD-like packages, i.e. they are downloaded automatically at compile-time (if needed) and linked against RIOT. For more information, please see the documentation in http://doc.riot-os.org/group__pkg.html

Currently supported external libraries are:
* [libcoap](http://libcoap.sourceforge.net/) for the [Constrained Application Protocol (CoAP)](http://datatracker.ietf.org/doc/draft-ietf-core-coap/)
* [oonf_api](http://olsr.org/git/oonf_api.git) - a network framework for developing MANET routing protocols
* [OpenThread](https://github.com/openthread/openthread) - An open-source implementation of the [Thread](http://threadgroup.org/What-is-Thread/Connected-Home) networking protocol
* [OpenWSN](http://www.openwsn.org) - an open-source implementation of a complete protocol stack (including [6TiSCH](http://datatracker.ietf.org/wg/6tisch/))
* [TLSF](http://tlsf.baisoku.org/) - two level segregated fit, general purpose memory allocator for real-time
