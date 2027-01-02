#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
# SPDX-License-Identifier: LGPL-2.1-only

import os
import sys

from testrunner import run

# CoreMark runs at least 10 s after an automatic calibration of up to ~10 s,
# on slow platforms each calibration step can take considerably longer.
TIMEOUT = 300



def testfunc(child):
    child.expect_exact("Starting CoreMark")
    clk = None
    if child.expect([r"Core clock \(Hz\)  : (\d+)", "CoreMark Size"],
                    timeout=TIMEOUT) == 0:
        clk = int(child.match.group(1))
    child.expect(r"Iterations/Sec   : (\d+\.\d+)", timeout=TIMEOUT)
    it_per_sec = float(child.match.group(1))
    valid = ["Correct operation validated."]
    if os.environ["BOARD"].startswith("native"):
        # The automatic calibration aims at test running for 10 s + 10%, but on
        # native background load can result in a run that is shorter than 10 s.
        valid.append("ERROR! Must execute for at least 10 secs for a valid result!")
    child.expect_exact(valid)
    child.expect_exact("CoreMark finished")

    if clk:
        print(f"\nCoreMark/MHz: {it_per_sec / (clk / 1e6):.3f}")
    print("\nSUCCESS")


if __name__ == "__main__":
    sys.exit(run(testfunc))
