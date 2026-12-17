#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2016 Freie Universität Berlin
# SPDX-License-Identifier: LGPL-2.1-only

import os
import sys
from testrunner import run

# accepted error of the reception time in ms
ACCEPTED_ERROR = 2
ACCEPTED_DELAY = ACCEPTED_ERROR

# High load on CI can skew the timing, but we want to avoid failed tests.
if os.environ.get('TEST_TIMING_RELAXED', '0') == '1':
    ACCEPTED_DELAY = 20


def testfunc(child):
    child.expect(r"Testing generic evtimer")
    child.expect(r"Are the reception times of all (\d+) msgs close to the supposed values?")
    numof = int(child.match.group(1))

    for i in range(numof):
        child.expect(r'At \s*(\d+) ms received msg %i: "#\d+ supposed to be (\d+)"' % i)
        # check if output is correct
        expected = int(child.match.group(2))
        actual = int(child.match.group(1))
        assert actual in range(expected - ACCEPTED_ERROR, expected + ACCEPTED_DELAY + 1)
        print(".", end="", flush=True)
    print("")
    print("All tests successful")


if __name__ == "__main__":
    sys.exit(run(testfunc))
