#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
# SPDX-License-Identifier: LGPL-2.1-only

import sys
from testrunner import run


def testfunc(child):
    res = child.expect([r"\d+ calls, \d+ interrupts, thread lost (\d+) times",
                        "periph_timer not available"])
    if res == 0:
        assert int(child.match.group(1)) == 0, "thread lost in msg_send_receive()"
    child.expect_exact("Test successful.")


if __name__ == "__main__":
    sys.exit(run(testfunc))
