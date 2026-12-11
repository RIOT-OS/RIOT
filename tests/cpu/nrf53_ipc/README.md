# nrf53_ipc

Test of the messages between the application and the network cores of the
nRF5340 (module `nrf53_ipc`).

The application core sends messages of 1 to 1500 bytes to the network core,
which sends each one back with its bytes reversed. The application core
checks every echo, then measures the round trip of 4, 16, 64, 256 and 1024
byte messages.

## Usage

`make flash` builds and flashes both cores: the `netcore` application on the
network core, then this one on the application core.

    make BOARD=nrf5340dk-app flash term

The application core prints `SUCCESS` when all echoes are right. The network
core prints on the second virtual COM port of the DK, every 1000 messages.
