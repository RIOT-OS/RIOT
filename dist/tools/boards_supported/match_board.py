#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026-27 Martine S. Lenders
# SPDX-License-Identifier: LGPL-2.1-only


"""Script used to match a board name from mistyped BOARD"""

import argparse
import copy
import difflib
import re
import os
import subprocess

__author__ = "Martine S. Lenders <mlenders@riot-os.org>"


MAKE = os.environ.get("MAKE", "make")
HAS_COLOR = not bool(int(os.environ.get("CC_NOCOLOR", "0")))
IS_TERMINAL = bool(os.environ.get("MAKE_TERMOUT", False))
BOARD_NAME_PART_DELIM = "[^0-9a-z]+"
N = 10
CUTOFF = 0.7


def info_boards():
    """Return result of `make info-boards` as list"""
    env = copy.deepcopy(os.environ)
    env.pop("BOARD")
    cmd = subprocess.run(
        [MAKE, "info-boards"],
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
        env=env,
        check=True,
        text=True,
    )
    for line in cmd.stdout.splitlines():
        if not re.search(r"^make\[\d+\]", line):
            return line.split()
    return []


def matches(word, possibilities, n, cutoff):
    """
    Matches board names to list of all boards.

    Same semantic as difflib.get_close_matches(), only that sub-words of a board-name
    (excluding non-letters or non-numbers) are also matched.

    This is necessary so that e.g. `BOARD=feather` also matches
    adafruit-feather-nrf52840-sense

    >>> matches("pba", ["native", "pba-d-01-kw2x", "remote-pa"], n=N, cutoff=CUTOFF)
    ['pba-d-01-kw2x', 'remote-pa']
    >>> matches(
    ...     "pba",
    ...     ["native", "pba-d-01-kw2x", "remote-pa", "samr21-xpro"],
    ...     n=N,
    ...     cutoff=CUTOFF,
    ... )
    ['pba-d-01-kw2x', 'remote-pa']
    """
    subwords = re.split(BOARD_NAME_PART_DELIM, word.lower())
    if not subwords:
        return []

    def similarity(a, b):
        return difflib.SequenceMatcher(a=a, b=b).ratio()

    def score(candidate):
        candidate = candidate.lower()
        parts = re.split(BOARD_NAME_PART_DELIM, candidate)
        ratios = [
            (
                1.0
                if subword in candidate
                else max(similarity(subword, part) for part in parts)
            )
            for subword in subwords
        ]
        return sum(ratios) / len(ratios)

    hits = sorted(
        (
            (s, c)
            for s, c in ((score(candidate), candidate) for candidate in possibilities)
            if s >= cutoff
        ),
        key=lambda pair: (-pair[0], pair[1]),
    )
    return [c for (_, c) in hits[:n]]


def _color(string, ansi_color):
    return f"{ansi_color}{string}\033[00m"


def color_red(string):
    """Color _string_ bold red in ANSI color."""
    if HAS_COLOR and IS_TERMINAL:
        return _color(string, "\033[1;31m")
    return f"{string}"


def color_green(string):
    """Color _string_ bold green in ANSI color."""
    if HAS_COLOR and IS_TERMINAL:
        return _color(string, "\033[1;32m")
    return f"{string}"


def color_yellow(string):
    """Color _string_ bold yellow in ANSI color."""
    if HAS_COLOR and IS_TERMINAL:
        return _color(string, "\033[1;33m")
    return f"{string}"


def color_blue(string):
    """Color _string_ bold blue in ANSI color."""
    if HAS_COLOR and IS_TERMINAL:
        return _color(string, "\033[1;34m")
    return f"{string}"


def color_white(string):
    """Color _string_ bold white in ANSI color."""
    if HAS_COLOR and IS_TERMINAL:
        return _color(string, "\033[1;37m")
    return f"{string}"


def main():
    """
    The main function.

    Parses command-line arguments, calls info_boards() and matches() and
    prints the results."""
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "user_board_name",
        help="The (potentially) wrong board name the user provided",
        metavar="user board name",
    )

    args = parser.parse_args()
    boards = info_boards()
    candidates = matches(args.user_board_name, boards, n=N, cutoff=CUTOFF)
    print(
        color_yellow(
            '\n\nThe specified board "'
            + color_red(args.user_board_name)
            + color_yellow('" does not exist. ')
        )
    )
    if candidates:
        print(color_green("\nDid you mean one of the following?"))
    for board in candidates:
        print(color_white(f" - {board}"))
    if candidates:
        print("")
    print(
        color_green("Use ")
        + color_white("`make info-boards`")
        + color_green(" to list supported boards or take a look at ")
        + color_blue("https://doc.riot-os.org/boards/"),
        end="",
    )


if __name__ == "__main__":
    main()
