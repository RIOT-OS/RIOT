#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 crasbe
# SPDX-License-Identifier: LGPL-2.1-only

import sys
from testrunner import run


def testfunc(child):
    child.expect_exact("IRQ state tracking: [SUCCESS]")
    child.expect_exact("Nested locks: [SUCCESS]")
    child.expect_exact("ISR runs without lock: [SUCCESS]")
    child.expect_exact("ISR deferred while lock held: [SUCCESS]")
    child.expect_exact("TEST PASSED")


if __name__ == "__main__":
    sys.exit(run(testfunc))
