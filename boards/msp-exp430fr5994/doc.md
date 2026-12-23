@defgroup    boards_msp_exp430fr5994 MSP-EXP430FR5994 LaunchPad
@ingroup     boards
@brief       Support for the TI MSP-EXP430FR5994 LaunchPad

## Overview

The [MSP-EXP430FR5994] LaunchPad is a development board by Texas Instruments
for the MSP430FR5994 MCU. It contains an eZ-FET debug probe that provides
programming, debugging and a backchannel UART via a single USB connection.

## MCU

| MCU               | TI MSP430FR5994                                               |
|:----------------- |:------------------------------------------------------------- |
| Family            | MSP430 FR5xx/FR6xx                                            |
| Vendor            | Texas Instruments                                             |
| RAM               | 8 KiB                                                         |
| FRAM              | 256 KiB (48 KiB usable by RIOT, see below)                    |
| Frequency         | up to 16 MHz (RIOT uses 16 MHz)                               |
| FPU               | no                                                            |
| Timers            | 6 (5x Timer_A, 1x Timer_B, all 16 bit)                        |
| ADCs              | 1x 12 bit ADC12_B                                             |
| UARTs             | 4 (eUSCI_A)                                                   |
| SPIs              | 8 (eUSCI_A and eUSCI_B)                                       |
| I2Cs              | 4 (eUSCI_B)                                                   |
| Vcc               | 1.8 V - 3.6 V                                                 |
| Datasheet MCU     | [Datasheet MSP430FR5994]                                      |
| User Guide MCU    | [User Guide MSP430FR5xx/FR6xx]                                |
| User Guide Board  | [User Guide MSP-EXP430FR5994]                                 |

[MSP-EXP430FR5994]: https://www.ti.com/tool/MSP-EXP430FR5994
[Datasheet MSP430FR5994]: https://www.ti.com/lit/gpn/msp430fr5994
[User Guide MSP430FR5xx/FR6xx]: https://www.ti.com/lit/pdf/slau367
[User Guide MSP-EXP430FR5994]: https://www.ti.com/lit/pdf/slau678

## Limitations

- RIOT uses the small memory model of the MSP430X CPU. Hence, only the lower
  48 KiB of the FRAM can be used for code and read-only data.
- The upper 4 KiB of the RAM are shared with the Low Energy Accelerator (LEA).
  RIOT uses all of the RAM and doesn't support the LEA.
- Only the peripherals listed in the features of the board are supported yet.
  In particular, there is no support for SPI, I2C, ADC, and the FRAM
  (via `periph_flashpage`) yet.

## On-board Peripherals

| Peripheral    | Pin       | RIOT                  |
|:------------- |:--------- |:--------------------- |
| LED1 (red)    | P1.0      | `LED0`                |
| LED2 (green)  | P1.1      | `LED1`                |
| Button S1     | P5.6      | `BTN0`                |
| Button S2     | P5.5      | `BTN1`                |
| Backchannel   | P2.0/P2.1 | `UART_DEV(0)`         |

The clock is configured to run the CPU at 16 MHz from the DCO and the
peripherals (submain clock) at 8 MHz. The auxiliary clock is sourced by the
on-board 32.768 kHz crystal. `TIMER_DEV(0)` (Timer_A0) is clocked from the
submain clock, `TIMER_DEV(1)` (Timer_B0) from the auxiliary clock.

## Flashing RIOT

The board is flashed via the on-board eZ-FET debug probe using
[mspdebug](https://dlbeer.co.nz/mspdebug/), which is built automatically
from source. Just run

```shell
make BOARD=msp-exp430fr5994 flash
```

@note       On Linux, the USB device of the eZ-FET needs to be accessible for
            your user. Udev rules like the following can be used:
            ```
            SUBSYSTEM=="usb", ATTRS{idVendor}=="2047", MODE="0660", GROUP="plugdev"
            KERNEL=="hidraw*", ATTRS{idVendor}=="2047", MODE="0660", GROUP="plugdev"
            ```
            The second rule is only needed to update the firmware of the
            eZ-FET, which re-enumerates as HID device during the update.

### Using the TI MSP Debug Stack

Alternatively, mspdebug can use the MSP Debug Stack by TI (`libmsp430.so`),
which has to be [downloaded](https://www.ti.com/tool/MSPDS) separately. It
uses the first CDC ACM interface of the eZ-FET:

```shell
LD_LIBRARY_PATH=<path to libmsp430.so> make BOARD=msp-exp430fr5994 \
    MSPDEBUG_PROGRAMMER=tilib MSPDEBUG_TTY=/dev/ttyACM0 flash
```

The MSP Debug Stack is also needed to update the firmware of the eZ-FET, e.g.
via `mspdebug tilib --allow-fw-update`. Make sure the board stays connected
during the update.

## Using the shell

stdio is available via the backchannel UART of the eZ-FET at 115200 Baud.
The eZ-FET provides two CDC ACM interfaces; the backchannel UART is the second
one. By default `/dev/ttyACM1` is used. If more boards are connected, use
`MOST_RECENT_PORT=1` to select the backchannel UART of the most recently
connected LaunchPad automatically:

```shell
make BOARD=msp-exp430fr5994 MOST_RECENT_PORT=1 term
```
