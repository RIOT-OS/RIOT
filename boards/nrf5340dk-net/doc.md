@defgroup    boards_nrf5340dk-net nRF5340DK network core
@ingroup     boards
@brief       Support for the network core of the nRF5340DK

### General information

The network core of the nRF5340 is a Cortex-M33 at 64 MHz, without FPU,
with 256 KiB of flash, 64 KiB of RAM and the radio. The application core,
@ref boards_nrf5340dk-app, starts it and gives it its pins: the network core
runs only when the application of the application core uses the
`nrf53_netcore` module (or `nrf53_ipc`, which needs it).

The `nrf53_ipc` module exchanges messages with the application core, see
@ref cpu_nrf53_ipc.

### Flash the board

The board is flashed with J-Link, on the network core of the nRF5340:

```shell
make BOARD=nrf5340dk-net -C examples/basic/hello-world flash
```

The application of the application core usually flashes it, see
`NETCORE_APP` in @ref boards_nrf5340dk-app.

### Accessing STDIO via UART

The STDIO is on the second virtual COM port of the on-board debugger, P0.20
(TX) and P0.22 (RX). On a Linux host, it is generally `/dev/ttyACM1`:

```shell
make BOARD=nrf5340dk-net -C examples/basic/hello-world term PORT=/dev/ttyACM1
```
