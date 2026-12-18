# NimBLE controller on the nRF5340 network core

This application only runs on the network core of the nRF5340
(`nrf5340dk-net` board): other boards run the NimBLE controller and host
together.

The NimBLE controller (link layer) runs on the network core of the nRF5340,
next to the radio. The NimBLE host and the application run on the
application core; both exchange HCI packets over `nrf53_ipc`.

A NimBLE application for the `nrf5340dk-app` board uses this application
for its network core by default: `make flash` builds and flashes both.

    make -C examples/networking/ble/nimble/nimble_gatt BOARD=nrf5340dk-app flash

Flash it alone with:

    make BOARD=nrf5340dk-net flash

The network core prints on the second virtual COM port of the DK.
