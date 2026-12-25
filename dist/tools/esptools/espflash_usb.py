#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Gunar Schorcht
# SPDX-License-Identifier: LGPL-2.1-only

"""
Flash an ESP32-S2 or ESP32-S3 with `usb_board_reset` and reset it afterwards.

With `usb_board_reset`, the application resets the chip into the download mode
of the ROM bootloader by setting the RTC_CNTL_FORCE_DOWNLOAD_BOOT flag. After
that, the device re-enumerates on the USB, as USB-OTG CDC-ACM device of the
ROM on the ESP32-S2 and as USB-Serial-JTAG device on the ESP32-S3.

This script

- waits until the device node of the ROM bootloader is accessible,
- connects to the ROM bootloader without reset, and falls back to the default
  reset if the chip is not in download mode, e.g. if the application on the
  ESP32-S3 uses the USB-Serial-JTAG interface or when flashing via an USB-UART
  bridge,
- flashes the chip,
- clears the RTC_CNTL_FORCE_DOWNLOAD_BOOT flag and resets the chip by the RTC
  watchdog with a timeout of about 1 s if it is connected via USB.

The serial port is closed before the watchdog resets the chip. Otherwise
esptool would try to reopen the port after the reset, which fails because the
device re-enumerates and the new device node might not be accessible yet.
"""

import argparse
import sys
import time

try:
    import termios
except ImportError:
    termios = None

from esptool.cmds import attach_flash, run_stub, write_flash
from esptool.loader import ESPLoader
from esptool.logger import log
from esptool.targets import CHIP_DEFS
from esptool.util import FatalError


# RTC watchdog timeout of about 1 s in cycles of the RTC slow clock (RC_SLOW)
RTC_WDT_TIMEOUT = {
    "esp32s2": 90000,   # RC_SLOW ~90 kHz
    "esp32s3": 136000,  # RC_SLOW ~136 kHz
}

# time to wait until the device node of the ROM bootloader is accessible
PORT_TIMEOUT = 5


def _int(value):
    return int(value, 0)


def _open(chip, port):
    """Open the port, wait until the device node is accessible."""
    deadline = time.monotonic() + PORT_TIMEOUT
    while True:
        try:
            return CHIP_DEFS[chip](port)
        except FatalError:
            if time.monotonic() > deadline:
                raise
            time.sleep(0.2)


def _connect(chip, port):
    """Connect to the ROM bootloader, without reset if possible."""
    deadline = time.monotonic() + PORT_TIMEOUT
    while True:
        esp = _open(chip, port)
        try:
            esp.connect("no-reset", attempts=1, warnings=False)
            return esp
        except OSError:
            # device node exists but the device is not (yet) usable
            esp._port.close()
            if time.monotonic() > deadline:
                raise
            time.sleep(0.2)
        except FatalError:
            # chip is not in download mode, connect() has closed the port
            break

    # The chip is not in download mode, e.g. because the application uses
    # the USB-Serial-JTAG interface on the ESP32-S3 or the chip is connected
    # via an USB-UART bridge. Reset it into download mode.
    log.print("Chip is not in download mode, trying default reset")
    esp = _open(chip, port)
    try:
        esp.connect("default-reset")
        return esp
    except OSError:
        # The device disappeared during the reset, e.g. because the host
        # detected the USB board reset of the application only with a delay.
        # The chip is in download mode now, so wait for the device node.
        try:
            esp._port.close()
        except OSError:
            pass

    deadline = time.monotonic() + PORT_TIMEOUT
    while True:
        esp = _open(chip, port)
        try:
            esp.connect("no-reset", warnings=False)
            return esp
        except OSError:
            esp._port.close()
            if time.monotonic() > deadline:
                raise
            time.sleep(0.2)


def _uses_usb(esp):
    if esp.uses_usb_otg():
        return True
    uses_usb_jtag_serial = getattr(esp, "uses_usb_jtag_serial", None)
    return uses_usb_jtag_serial is not None and uses_usb_jtag_serial()


def _keep_dtr_rts_on_close(port):
    """Keep the DTR/RTS levels when the port is closed."""
    if termios is None:
        return
    try:
        fd = port.fileno()
        attrs = termios.tcgetattr(fd)
        attrs[2] &= ~termios.HUPCL
        termios.tcsetattr(fd, termios.TCSANOW, attrs)
    except (AttributeError, OSError, termios.error) as e:
        log.warning(f"Could not clear HUPCL of the serial port: {e}")


def _watchdog_reset(esp, timeout):
    """Reset via RTC watchdog, returns immediately (see RTC_WDT_TIMEOUT)."""
    log.print("Hard resetting with a watchdog...")
    esp.write_reg(esp.RTC_CNTL_WDTWPROTECT_REG, esp.RTC_CNTL_WDT_WKEY)  # unlock
    esp.write_reg(esp.RTC_CNTL_WDTCONFIG1_REG, timeout)  # timeout
    esp.write_reg(esp.RTC_CNTL_WDTCONFIG0_REG,
                  (1 << 31) | (5 << 28) | (1 << 8) | 2)  # enable WDT
    esp.write_reg(esp.RTC_CNTL_WDTWPROTECT_REG, 0)  # lock


def main():
    parser = argparse.ArgumentParser(
        description="Flash an ESP32-S2/S3 with usb_board_reset and reset it")
    parser.add_argument("--chip", required=True, choices=RTC_WDT_TIMEOUT.keys(),
                        help="Target chip type")
    parser.add_argument("--port", "-p", required=True,
                        help="Serial port device")
    parser.add_argument("--baud", "-b", type=int, default=ESPLoader.ESP_ROM_BAUD,
                        help="Baud rate used for flashing")
    parser.add_argument("--flash-mode", default="keep",
                        help="SPI flash mode written to the image header")
    parser.add_argument("--flash-freq", default="keep",
                        help="SPI flash frequency written to the image header")
    parser.add_argument("--flash-size", default="detect",
                        help="SPI flash size written to the image header")
    parser.add_argument("addr_file", nargs="+",
                        help="Pairs of flash address and binary file")
    args = parser.parse_args()

    if len(args.addr_file) % 2:
        parser.error("flash addresses and binary files have to be given in pairs")

    addr_data = [(_int(args.addr_file[i]), args.addr_file[i + 1])
                 for i in range(0, len(args.addr_file), 2)]

    with _connect(args.chip, args.port) as esp:
        esp = run_stub(esp)
        if args.baud > ESPLoader.ESP_ROM_BAUD:
            esp.change_baud(args.baud)
        attach_flash(esp)
        write_flash(esp, addr_data,
                    flash_freq=args.flash_freq,
                    flash_mode=args.flash_mode,
                    flash_size=args.flash_size,
                    compress=True)

        if _uses_usb(esp):
            esp.write_reg(esp.RTC_CNTL_OPTION1_REG, 0,
                          esp.RTC_CNTL_FORCE_DOWNLOAD_BOOT_MASK)
            _keep_dtr_rts_on_close(esp._port)
            _watchdog_reset(esp, RTC_WDT_TIMEOUT[args.chip])
        else:
            esp.hard_reset()


if __name__ == "__main__":
    try:
        main()
    except FatalError as e:
        print(f"A fatal error occurred: {e}", file=sys.stderr)
        sys.exit(2)
