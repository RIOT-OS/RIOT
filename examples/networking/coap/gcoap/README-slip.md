`Makefile.slip` assumes use of a SAMR21 Xplained Pro. This file describes how we use the board as a border router. See the [SLIP instructions][1] for the gnrc_border_router example for more background.

## Background -- Building
Build commands, for reference:

    make clean BOARD="samr21-xpro"

    # Use -f only for border router!
    make -f Makefile.slip BOARD="samr21-xpro"

    ../../../../dist/tools/usb-serial/list-ttys.sh
    # Use -f only for border router!
    make -f Makefile.slip flash BOARD="samr21-xpro" PORT="/dev/ttyACM0"

    make term BOARD="samr21-xpro" PORT="/dev/ttyACM0"

## USB serial port
The USB serial port requires a USB-TTL converter cable with 3.3 V output.

Pin connections for SAMR21 board:

* PA23 (RX) -- TXD wire
* PA22 (TX) -- RXD wire
* GND -- GND wire

## Network configuration
We will define two networks:

1. `bbbb` Between Border Router (BR) and Ubuntu host over TUN
2. `aaaa` Between RIOT router node and BR over 6LoWPAN


### Between Border Router (BR) and Ubuntu host over TUN

We will need the `sliptty` tooling, which pipes IP packets and our stdio over the serial connection.

    cd ../../../../dist/tools/sliptty/
    make sliptty
    sudo ./sliptty /dev/ttyACM0

This will create the TUN interface `sl0` which we now need to configure. Open a new terminal so sliptty keeps running.

    sudo ip addr add bbbb::1/64 dev sl0
    sudo ip link set up sl0
    sudo ip -6 route add aaaa::/64 dev tun0

### Between RIOT router node and BR over 6LoWPAN

To configure the RIOT router node, we use the RIOT shell. Go back to the terminal running `sliptty`, press ENTER once.
Then type `help` + ENTER to send it. You will get a list of the available RIOT commands.
We configure the interface to the `bbbb` network on the border router using `ifconfig`. The example commands below assume SLIP is on interface 8. You can tell which of your interfaces is SLIP by checking the `Link type` attribute which is `wired` for SLIP and `wireless` for the 6LoWPAN interface.

    # Set address for SLIP interface
    ifconfig 8 add unicast bbbb::2/64

Next configure the interface for the `aaaa` network on the BR. Strictly speaking, it is not necessary to define this address. However, it is convenient for typing, because RIOT automatically creates a more verbose address based on the MAC address for the interface.

    ifconfig 7 add unicast aaaa::1/64
    rpl init 7

Next, configure the interface on the `aaaa` network on the RIOT router mote.

    ifconfig 7 add unicast aaaa::2/64
    rpl init 7

Finally, set the BR as the RPL DAG root.

    rpl root 1 aaaa::1

Ping the TUN interface from the router mote, via the BR:

    ping bbbb::1

[1]: https://github.com/RIOT-OS/RIOT/tree/master/examples/networking/gnrc/border_router    "SLIP instructions"
