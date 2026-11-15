@defgroup    boards_nrf5340dk-app nRF5340DK
@ingroup     boards
@brief       Support for the nRF5340DK-app board

### General information

The nRF5340DK is a devboard based on nRF5340 MCU which offers a dual core
Cortex-M33 with one application core and one network core.
The network core is able to handle Bluetooth 5.3, BLE, mesh, NFC (only tag emulation, no reader support), Thread and
Zigbee connectivity.
This board is the application core, see @ref boards_nrf5340dk-net for the
network core.

The board features four LEDs, four user buttons/switches and a reset button.

### Links

- [nRF5340DK web page](https://infocenter.nordicsemi.com/topic/ug_nrf5340_dk/UG/dk/intro.html)
- [documentation and hardware description](https://infocenter.nordicsemi.com/index.jsp?topic=%2Fstruct_nrf53%2Fstruct%2Fnrf5340.html)

### Flash the board

The board is flashed using JLink or nrfjprog software. Programs needs to
be installed.

The process is automated in the usual `make flash` target.

### Accessing STDIO via UART

The STDIO is directly accessible via the USB port. On a Linux host, it's
generally mapped to `/dev/ttyACM0`.

Use the `term` target to connect to the board serial port<br/>

```shell
make BOARD=nrf5340dk-app -C examples/basic/hello-world term
```

### Network core

The application core keeps the network core off, unless the application
uses the `nrf53_netcore` module: the application core then starts the
network core, and gives it the pins of its UART (P0.20 and P0.22, the
second virtual COM port). The `nrf53_ipc` module exchanges messages between
both cores, see @ref cpu_nrf53_ipc.

`NETCORE_APP` names an application for the network core: when the
application uses the network core, `make flash` builds `NETCORE_APP` for the
`nrf5340dk-net` board and flashes it, then flashes the application of the
application core, which starts the network core. An application that does
not use the network core neither starts it nor flashes `NETCORE_APP`.

```shell
make BOARD=nrf5340dk-app -C tests/cpu/nrf53_ipc flash term
make BOARD=nrf5340dk-app USEMODULE=nrf53_netcore NETCORE_APP=<path> flash
```

`NETCORE_APP` is an application like the others for the `nrf5340dk-net`
board, e.g. to flash only the network core:

```shell
make BOARD=nrf5340dk-net -C <path> flash
```

NimBLE runs its host on the application core and its controller on the
network core: a NimBLE application uses
`examples/networking/ble/nimble/nimble_netcore` as `NETCORE_APP` by default.
