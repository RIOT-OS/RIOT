#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Gunar Schorcht
# SPDX-License-Identifier: LGPL-2.1-only

import sys
from testrunner import run


def testfunc(child):
    child.expect_exact("then press s to start the test")
    child.sendline("s")
    result = child.expect_exact(["TEST PASSED", "TEST FAILED"])
    assert result == 0


if __name__ == "__main__":
    sys.exit(run(testfunc))
