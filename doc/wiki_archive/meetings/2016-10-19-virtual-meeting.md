---
title: Virtual Meeting on October 19, 2016
lastUpdated: 2016-10-19
---

### Attendees
 * Martine (FU Berlin)
 * Peter (HAW Hamburg)
 * Cenk (HAW Hamburg)
 * Markus Blechschmidt (HAW Hamburg)
 * Emmanuel Baccelli (INRIA)
 * Paco (INRIA)

### Minutes
 * Minute takers:
   - Martine
   - Peter
 * [Original minutes][Pad minutes]

### Proposed Agenda

 1. [Switch-over to Mumble?](#switch-over-to-mumble)
 2. [2016.10 Release](#201610-release)
 3. [Road-map after the release](#road-map-after-the-release)
 4. [BLE](#ble)

## Switch-over to Mumble?
 * At this meeting alone we had several problems so we switched over to Mumble adhoc
 * Emmanuel will update the [wiki page](/wiki_archive/meetings/remote-participation/)

## 2016.10 Release
 * Martine asks for help in filling the RIOT release [projekt tracker][Release 2016.10 project]
 * Martine will add milestone for the next release (note: [done][Release 2017.01 milestone])
 * Next release will be managed by HAW (Peter?)
   - Martine will prepare also prepare project for that on GitHub after the release
 * Martine needs `gnrc_sock` for the [Hackathon on Oct 29][Ladies that FOSS], so early review of [#5772][5772] (incl. dependencies) would be appreciated

## Road-map after the release
 * Emmanuel, Kaspar and Oleg collected data for a road-map for after 2016.10 for better overview over priorities
 * Will share draft with maintainers for review and editing in the wiki
 * Divided by areas with assigned contacts/steering persons
 * Current assignments are tentative

## BLE
 * Last week: OpenIoT summit (Oleg attended, see [mail][OpenIoT summary] [note: sadly only posted to internal steering mailing list :(])
 * Open Source Implementations for BLE out there (e.g [MyNewt][MyNewt BLE] sadly of incompatible license, APL)
 * Maybe someone wants to provide a pkg?
 * Another alternative: Zephyr port will come from Nordic (FOSS version of [`nordic_softdevice_ble` package][Nordic BLE package])

[Pad Minutes]: http://www.yourpart.eu/p/riot-2016-10-19-virtual-meeting
[Release 2016.10 project]: https://github.com/RIOT-OS/RIOT/projects/4
[Release 2017.01 milestone]: https://github.com/RIOT-OS/RIOT/milestone/16
[Ladies that FOSS]: https://www.wikimedia.de/wiki/LadiesthatFOSS
[5772]: https://github.com/RIOT-OS/RIOT/pull/5772
[OpenIoT summary]: https://lists.riot-os.org/mailman/private/internal/2016-October/003626.html
[MyNewt BLE]: https://github.com/apache/incubator-mynewt-core/tree/master/net/nimble
[Nordic BLE package]: https://github.com/RIOT-OS/RIOT/tree/master/pkg/nordic_softdevice_ble
