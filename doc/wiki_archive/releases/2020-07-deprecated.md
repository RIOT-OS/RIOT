---
title: "2020.07: Deprecated and Removed Features"
lastUpdated: 2020-07-28
---

- ~~Device driver-side support for [`NETOPT_IPV6_IID`](https://doc.riot-os.org/group__net__netopt.html#gga19e30424c1ab107c9c84dc0cb29d9906a74f1c2aac469e1132c28cb902007ecfe) (see [PR #14354](https://github.com/RIOT-OS/RIOT/pull/14354))~~ (merged)
- ~~[`gcoap_finish()`](https://doc.riot-os.org/group__net__gcoap.html#gaa39b51493945603cfde6d54a50b843a0) and all related options (see [#14550](https://github.com/RIOT-OS/RIOT/pull/14550))~~ (merged)
    - ~~Options are not used by `gcoap_finish()` but by other functions, so state unclear:~~
        - ~~[`CONFIG_GCOAP_OBS_OPTIONS_BUF`](https://doc.riot-os.org/group__net__gcoap__conf.html#ga2b7ff828858b822e3fb98ab244b77b3f)~~
        - ~~[`CONFIG_GCOAP_REQ_OPTIONS_BUF`](https://doc.riot-os.org/group__net__gcoap__conf.html#ga2c981d6fe7a0a37f4065ad579c467600)~~
        - ~~[`CONFIG_GCOAP_RESP_OPTIONS_BUF`](https://doc.riot-os.org/group__net__gcoap__conf.html#ga79fd9a3869ba389e64476009bb023961)~~
- ~~[`gnrc_nettest` module](https://doc.riot-os.org/group__net__gnrc__nettest.html) (see [PR #14306](https://github.com/RIOT-OS/RIOT/pull/14306))~~ (merged)
- ~~[`NETOPT_LINK_CONNECTED`](https://doc.riot-os.org/group__net__netopt.html#gaa5050d96c4c641ba80fd66a8ff4f5a06) (see [PR #14493](https://github.com/RIOT-OS/RIOT/pull/14493))~~ (merged)
- ~~[`emb6` package](https://doc.riot-os.org/group__pkg__emb6.html) (see [PR #14494](https://github.com/RIOT-OS/RIOT/pull/14494))~~ (merged)
