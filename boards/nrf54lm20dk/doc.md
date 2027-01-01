@defgroup    boards_nrf54lm20dk nRF54LM20 DK
@ingroup     boards
@brief       Support for the nRF54LM20 DK board

## General information

The nRF54LM20 DK is a development kit for the nRF54LM20B SoC, an
ultra-low-power wireless MCU featuring an ARM Cortex-M33 application core
running at 128 MHz, a RISC-V coprocessor (FLPR), 2 MB of RRAM non-volatile
memory, 512 KB of SRAM, a 2.4 GHz multiprotocol radio (Bluetooth LE, 802.15.4,
...), a high-speed USB peripheral and the Axon NPU.

Currently, only the Cortex-M33 application core is supported by RIOT. The Axon
NPU is not supported.

The board features four LEDs (active high), four user buttons/switches and a
reset button.

| Feature   | Pins                                                      |
|:--------- |:--------------------------------------------------------- |
| LEDs      | LED0: P1.22, LED1: P1.25, LED2: P1.27, LED3: P1.28        |
| Buttons   | BTN0: P1.26, BTN1: P1.09, BTN2: P1.08, BTN3: P0.05        |
| Console   | UARTE30, TX: P0.06, RX: P0.07 (115200 baud)               |
| UART1     | UARTE20, TX: P1.16, RX: P1.17 (second virtual COM port)   |
| SPI       | SPIM22, SCLK: P3.03, MOSI: P3.00, MISO: P3.01             |
| PWM       | PWM20, on LED0 to LED3                                    |

## Links

- [nRF54LM20B web page](https://www.nordicsemi.com/Products/nRF54LM20B)
- [nRF54L documentation](https://docs.nordicsemi.com/category/nrf54l-series)

## Flash the board

The board is flashed using the on-board SEGGER J-Link debugger.
Flashing the nRF54LM20B requires a J-Link software version that supports the
device (tested with V9.50).

The process is automated in the usual `make flash` target:

```shell
make BOARD=nrf54lm20dk -C examples/basic/hello-world flash
```

## Accessing STDIO via UART

The STDIO is accessible via the USB port: the on-board debugger exposes two
virtual COM ports, the RIOT console is connected to the **first** one
(generally mapped to `/dev/ttyACM0` on a Linux host). The second virtual COM
port (UARTE20, TX: P1.16, RX: P1.17) is available as secondary UART.

Use the `term` target to connect to the board serial port:

```shell
make BOARD=nrf54lm20dk -C examples/basic/hello-world term
```
