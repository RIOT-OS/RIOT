# SPDX-FileCopyrightText: 2026 Martine S. Lenders <mlenders@riot-os.org>
# SPDX-License-Identifier: LGPL-2.1-only

import logging
import os
import sys
import time
import unittest

from riotctrl.ctrl import RIOTCtrl
from testrunner.spawn import flush_child, MAKE_TERM_CONNECT_DELAY

"""Base for the riotctrl_shell test cases"""


class TestBase(unittest.TestCase):
    DEBUG = bool(int(os.environ.get("DEBUG_TEST", "0")))

    @classmethod
    def setUpClass(cls):
        cls.ctrl = RIOTCtrl()
        cls.ctrl.reset()
        cls._init_term()
        cls.logger = logging.getLogger(cls.__name__)
        if cls.DEBUG:
            cls.logger.setLevel(logging.DEBUG)

    @classmethod
    def _init_term(cls):
        cls.sleep_after_restart()
        cls.ctrl.start_term()
        if cls.DEBUG:
            cls.ctrl.term.logfile = sys.stdout
        cls.flush_term()
        cls.init_shell_interaction()

    @classmethod
    def tearDownClass(cls):
        cls.ctrl.stop_term()

    @staticmethod
    def sleep_after_restart():
        # as with testrunner.spawn.setup_child(),
        # on platforms exposing UART over USB, wait a little before connecting to
        # the serial terminal. This gives time for stdio to be ready.
        if MAKE_TERM_CONNECT_DELAY > 0:
            time.sleep(MAKE_TERM_CONNECT_DELAY)

    @classmethod
    def restart_node(cls, check_reboot_text=None):
        if MAKE_TERM_CONNECT_DELAY > 0:
            # fully reset node and reconnect to UART over USB after it got destroyed
            # in reset
            cls.ctrl.stop_term()
            cls.ctrl.reset()
            cls._init_term()
        else:
            assert hasattr(cls.shell, "reboot"), (
                "Restart node requires Reboot ShellInteraction. "
                f"Please inherit for `cls.shell` ({type(cls.shell)})."
            )
            # Just a power-cycle is enough
            res = cls.shell.reboot()
            if check_reboot_text:
                check_reboot_text(res)

    def setUp(self):
        self.flush_term()

    @classmethod
    def init_shell_interaction(cls):
        pass

    @classmethod
    def flush_term(cls):
        flush_child(cls.ctrl.term)
