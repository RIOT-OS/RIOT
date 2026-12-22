#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Christopher Büchse <christopher.buechse@tuhh.de>
# SPDX-License-Identifier: LGPL-2.1-only

import sys
import time

from testrunner import run

TEST_LINES = 500


def testfunc(child):
    # let the buffer of the terminal fill up, so that write() has to wait
    child.expect_exact("line 000:")
    time.sleep(0.5)
    child.expect_exact("DONE")

    output = "line 000:" + child.before
    for i in range(TEST_LINES):
        line = f"line {i:03}: the quick brown fox jumps over the lazy dog\r\n"
        assert line in output, f"line {i} is incomplete"

    print("TEST SUCCESSFUL")


if __name__ == "__main__":
    sys.exit(run(testfunc, echo=False))
