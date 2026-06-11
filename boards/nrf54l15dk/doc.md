@defgroup    boards_nrf54l15dk nRF54L15-DK
@ingroup     boards
@brief       Support for the nRF54L15-DK board

## General information

The nRF54L15-DK is a development kit for the nRF54L15 SoC, an ultra-low-power
wireless MCU featuring an ARM Cortex-M33 application core running at 128 MHz,
a RISC-V coprocessor (FLPR), 1.5 MB of RRAM non-volatile memory, 256 KB of
SRAM and a 2.4 GHz multiprotocol radio (Bluetooth LE, 802.15.4, ...).

Currently, only the Cortex-M33 application core is supported by RIOT. The
radio can be used in IEEE 802.15.4 mode.

The board features four LEDs (active high), four user buttons/switches and a
reset button.

| Feature   | Pins                                                      |
|:--------- |:--------------------------------------------------------- |
| LEDs      | LED0: P2.09, LED1: P1.10, LED2: P2.07, LED3: P1.14        |
| Buttons   | BTN0: P1.13, BTN1: P1.09, BTN2: P1.08, BTN3: P0.04        |
| Console   | UARTE30, TX: P0.00, RX: P0.01 (115200 baud)               |
| UART1     | UARTE20, TX: P1.04, RX: P1.05 (second virtual COM port)   |
| SPI       | SPIM22, SCLK: P1.11, MOSI: P1.06, MISO: P1.07             |

With the `periph_uart_hw_fc` module, UART1 uses P1.06 (RTS) and P1.07 (CTS),
the MOSI and MISO pins of the SPI bus: the two can't be used together.

## Links

- [nRF54L15-DK web page](https://www.nordicsemi.com/Products/Development-hardware/nRF54L15-DK)
- [nRF54L15-DK documentation](https://docs.nordicsemi.com/bundle/ug_nrf54l15_dk/page/UG/nRF54L15_DK/intro/intro.html)

## Flash the board

The board is flashed using the on-board SEGGER J-Link debugger.
Flashing the nRF54L15 requires a J-Link software version that supports the
device (V9.x or higher).

The process is automated in the usual `make flash` target:

```shell
make BOARD=nrf54l15dk -C examples/basic/hello-world flash
```

## Accessing STDIO via UART

The STDIO is accessible via the USB port: the on-board debugger exposes two
virtual COM ports, the RIOT console is connected to the **first** one
(generally mapped to `/dev/ttyACM0` on a Linux host). The second virtual COM
port (UARTE20, TX: P1.04, RX: P1.05) is available as secondary UART.

Use the `term` target to connect to the board serial port:

```shell
make BOARD=nrf54l15dk -C examples/basic/hello-world term
```
