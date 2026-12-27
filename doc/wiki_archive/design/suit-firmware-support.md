---
title: SUIT-compliant RIOT Firmware Support
lastUpdated: 2019-03-21
---

The page gathers pointers and a how-to for experimental [SUIT](https://datatracker.ietf.org/wg/suit/documents/) support in RIOT.

## Plans for [IETF 104 Hackathon](https://trac.ietf.org/trac/ietf/meeting/wiki/104hackathon)

Plug your board! We have prepared a [SUIT firmware update harness in RIOT](https://github.com/kaspar030/RIOT/blob/ota_suit_v2/examples/suit_update/README.md), with which you can update the firmware of your IoT device using the SUIT architecture and [suit-cbor-manifest-01](https://tools.ietf.org/html/draft-moran-suit-manifest-01) over CoAP and USB serial.
You can consider the below goals:

- Hackathon goals for SUIT connoisseurs: update the harness to the latest version of the cbor-manifest spec
  1. implement [suit-cbor-manifest-v4](https://tools.ietf.org/html/draft-moran-suit-manifest-04) parser / validator, we suggest by default to hook it like done [here](https://github.com/kaspar030/RIOT/tree/ota_suit_v2/sys/suit/v1).
  2. integrate a suit-cbor-manifest-v4 generator in the RIOT SUIT harness, we suggest by default to hook it like done [here](https://github.com/kaspar030/RIOT/tree/ota_suit_v2/dist/tools/suit_v1).
  3. gather questions on v4 spec and gather feedback/suggestions for v5 (talk to @bremoran or @emmanuelsearch)

- Potential hackathon goals for other RIOTers:
  1. (replicate the SUIT workflow see below)
  2. test USB support (instead of ethos) in the SUIT workflow (see this [PR](https://github.com/kaspar030/RIOT/pull/46) and maybe ask @bergzand)
  3. add [riotboot](https://github.com/RIOT-OS/RIOT/tree/master/bootloaders/riotboot) support to more boards
  4. help shape/review PRs merging bits of the hackathon branch into the master branch

- Potential hackathon goals for newbies:
  1. setup your RIOT environment (see below)
  2. replicate the SUIT workflow with RIOT
  3. have a chat to figure out what next!

## Preliminaries: Quick Setup

Hardware requirements: a board supported by RIOT, connected via USB to your laptop.

1. Get needed toolchain or install Vagrant, follow these [SETUP INSTRUCTIONS](/wiki_archive/design/suit-hackathon-setup/).

2. Fetch RIOT SUIT Hackathon Branch, inside cloned RIOT repo:

`git fetch https://github.com/kaspar030/RIOT ota_suit_v2 ; git checkout -b <BRANCH_NAME> FETCH_HEAD`

3. Install the suit_example dependencies, follow instructions in this [README](https://github.com/kaspar030/RIOT/blob/ota_suit_v2/examples/suit_update/README.md)

## Replicate the SUIT firmware update with RIOT

Plug your SAMR21 or your nrf52 (or any other board supporting [riotboot](https://github.com/RIOT-OS/RIOT/tree/master/bootloaders/riotboot)) to your computer via USB.
Build and run the SUIT example as instructed in this [README](https://github.com/kaspar030/RIOT/blob/ota_suit_v2/examples/suit_update/README.md).
Happy updates!

## Learn more about RIOT's experimental harness for SUIT firmware update
- An overview of the test harness and its building blocks can be found [HERE](/wiki_archive/design/suit-hackathon-test-harness/).
- Technical details on are provided in this [README](https://github.com/kaspar030/RIOT/blob/ota_suit_v2/examples/suit_update/README.md).

## Other useful links
- checkout an initial generator for [cbor-suit-manifest-v4](https://github.com/ARMmbed/suit-manifest-generator/blob/ex-gen-moran-suit-manifest-04/example-generator-moran-suit-manifest-04/make-examples.py)
- check out the [SUIT architecture](https://tools.ietf.org/pdf/draft-ietf-suit-architecture-01.pdf).
