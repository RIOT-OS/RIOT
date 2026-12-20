#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Gunar Schorcht
# SPDX-License-Identifier: LGPL-2.1-only

import sys
from testrunner import run


def testfunc(child):
    child.expect(r"Arduino analog pins A0 \.\.\. A(\d+)")
    last = int(child.match.group(1))
    child.sendline("s")
    for i in range(last + 1):
        child.expect(r"A{}: ADC_LINE\(\d+\), analogRead\(\) = (-?\d+)".format(i))
        value = int(child.match.group(1))
        assert 0 <= value <= 1023, "A{}: analogRead() failed".format(i)
    child.expect_exact("[SUCCESS]")


if __name__ == "__main__":
    sys.exit(run(testfunc))
