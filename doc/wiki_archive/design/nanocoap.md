---
title: nanocoap
lastUpdated: 2019-11-17
---

nanocoap is a native implementation of [CoAP for RIOT](/wiki_archive/design/coap/). Client messages are processed synchronously: a client waits for the the function that sends the request to return with the response. A CoAP server runs in a dedicated application thread.

## Feature Status

| Feature | Description |
| ------- | ---------- |
| Confirmable message type | Supports piggybacked ACKs |
| [Block extension](https://tools.ietf.org/html/rfc7959) | Complete  |
| [Observe extension](https://tools.ietf.org/html/rfc7641) | Not implemented |

## Learning More
See the online API documentation for [nanocoap itself](http://doc.riot-os.org/group__net__nanocoap.html), as well as generic [CoAP definitions](http://doc.riot-os.org/group__net__coap.html). Also, see the [examples/nanocoap_server](https://github.com/RIOT-OS/RIOT/tree/master/examples/nanocoap_server) app.

## Open PRs

| Topic | Status |
| ----- | ------ |

See all open 'nanocoap' [PRs](https://github.com/RIOT-OS/RIOT/pulls?utf8=%E2%9C%93&q=is%3Apr+sort%3Aupdated-desc+nanocoap+is%3Aopen+) and [Issues](https://github.com/RIOT-OS/RIOT/issues?utf8=%E2%9C%93&q=is%3Aissue+is%3Aopen+sort%3Aupdated-desc+nanocoap). See all CoAP-tagged [PRs](https://github.com/RIOT-OS/RIOT/pulls?q=is%3Apr+is%3Aopen+sort%3Aupdated-desc+label%3ACoAP) and [Issues](https://github.com/RIOT-OS/RIOT/issues?q=is%3Aissue+is%3Aopen+label%3ACoAP).

## Roadmap
See [#9309](https://github.com/RIOT-OS/RIOT/issues/9309) for combined gcoap and nanocoap roadmap for options handling. As of 11/2018, much of this work has been completed.

The blockwise API was completed with [#10732](https://github.com/RIOT-OS/RIOT/issues/10732). However, some old implementations remain; see candidate list below. Deprecate them and replace usage as appropriate.
* `coap_put_option_block1()` -- replace with `coap_opt_put_block1_control()`
* `coap_put_block1_ok()` -- currently a wrapper around `coap_put_option_block1()`; still necessary?
* `coap_get_blockopt()` -- replace with `coap_get_block()`?
* `coap_block1_t` -- rename to `coap_block_t`

[#12074](https://github.com/RIOT-OS/RIOT/issues/12074)  adds `coap_opt_get_next()` to the nanocoap interface to iterate over options. Replace use of the nanocoap internal `coap_iterate_option()`, which only iterates over a single option.

[#11093](https://github.com/RIOT-OS/RIOT/pull/11093) adds definitions for the new methods FETCH, PATCH, and iPATCH. Add full support for them.

Extend `nanocoap_request()` to allow sending a request non-confirmably.

## Milestones
| Release | Description |
| ------- | ----------- |
| 2019.10 | Complete blockwise implementation ([#10732](https://github.com/RIOT-OS/RIOT/pull/10732)) |
| 2018.10 | Added Block2 server support ([#8932](https://github.com/RIOT-OS/RIOT/pull/8932)) |
| 2018.10 | Get/Put specific string options based on generic string option functions ([#8920](https://github.com/RIOT-OS/RIOT/pull/8920)). |
| 2018.07 | Generalize `nanocoap_get()` to `nanocoap_request()` ([#9086](https://github.com/RIOT-OS/RIOT/pull/9086)). |
| 2018.07 | Use coap_pkt_t to create message, and use this to provide a simpler API for options ([#9085](https://github.com/RIOT-OS/RIOT/pull/9085)). |
| 2018.04 | Added Block1 server support ([#8788](https://github.com/RIOT-OS/RIOT/pull/8788)). |
| 2018.01 | Integrate as RIOT module ([#8123](https://github.com/RIOT-OS/RIOT/pull/8123)). Historically was an external package. |
