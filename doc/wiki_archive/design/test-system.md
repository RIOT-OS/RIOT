---
title: RIOT's New Test System
lastUpdated: 2014-12-07
---

This page acts as a hub for all wiki pages which are related to the new proposed test system for RIOT.

* [Requirements and challenges](/wiki_archive/design/test-system-requirements/)
* [Overview of the proposed architecture](/wiki_archive/design/test-system-architecture/)
* [Large scale testbed based protocol tests](/wiki_archive/design/test-system-testbeds/)
* [Current test coverage matrix for core and sys modules](/wiki_archive/design/test-system-coverage/)

## FAQ
### Will there be any changes to the unit test system?
**No.** Therefore, we highly encourage you to write unit tests according to [this](/advanced_tutorials/unittests/) howto.

### What will change for me as a developer?
* The new system will introduce means to test code which is currently only tested manually.
* You will be able to test hardware dependent code in our distributed test system.
* Hopefully, it will also be a system that performs faster by allowing developers/reviewers to selectively run tests which are most relevant for the code change (e.g.: a comment change doesn't require build tests and a change to an application doesn't require driver tests etc.)

## Meeting minutes
* [Minutes from the dedicated testing meeting on November 19, 2014](/wiki_archive/meetings/2014-11-19-virtual-testing-meeting/)

## TODO list
* Architecture -> in detail description of components missing; add testbed based protocol tests to overview
* Test coverage matrix -> sys modules missing
