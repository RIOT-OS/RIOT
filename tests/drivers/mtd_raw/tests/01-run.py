#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2020 Benjamin Valentin
# SPDX-License-Identifier: LGPL-2.1-only

import sys
from testrunner import run

# Erasing up to 16 MiB at once is slow on some flashes, e.g. about 150 s for
# the 8 MiB MX25R6435F of the nrf52840dk (datasheet maximum: 240 s).
ERASE_TIMEOUT = 300


def testfunc(child):
    child.sendline("mtd info")
    child.expect(r'mtd devices: (\d+)')
    mtd_numof = int(child.match.group(1))
    for dev in range(mtd_numof):
        child.sendline("test " + str(dev))
        child.expect_exact("[START]")
        child.expect_exact("[SUCCESS]")

        child.sendline("test_erase " + str(dev))
        child.expect_exact("[START]")
        child.expect_exact("[SUCCESS]", timeout=ERASE_TIMEOUT)


if __name__ == "__main__":
    sys.exit(run(testfunc))
