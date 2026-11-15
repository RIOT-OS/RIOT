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
(TX) and P0.22 (RX). On a Linux host, it is generally `/dev/ttyACM1`, the
default port of the board. Set `PORT` when it is another one:

```shell
make BOARD=nrf5340dk-net -C examples/basic/hello-world term
```

### Running the tests

The network core runs only when the application of the application core
starts it, and the tests of the network core don't flash the application
core. Flash an application which starts the network core first, e.g. the
`nrf53_ipc` test, then run the tests:

```shell
make BOARD=nrf5340dk-app -C tests/cpu/nrf53_ipc flash
make BOARD=nrf5340dk-net -C tests/core/thread_basic flash test
```

The same applies to `compile_and_test_for_board.py`:

```shell
./dist/tools/compile_and_test_for_board/compile_and_test_for_board.py . nrf5340dk-net
```
