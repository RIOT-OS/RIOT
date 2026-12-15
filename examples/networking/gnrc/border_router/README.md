# gnrc_border_router using automatic configuration
This setup uses a single serial interface, ethos (Ethernet Over Serial)
and UHCP (micro Host Configuration Protocol) (using DHCPv6 alternatively is also
possible).
Ethos multiplexes serial data to separate ethernet packets from shell commands.
UHCP is in charge of configuring the wireless interface prefix
and routes on the BR.

The script `start_network.sh` enables a *ready-to-use* BR in only one command.

## Uplink

The border router will route packets between a 6Lo network (PAN) and a 'normal'
IPv6 network (i.e. the Internet).

This requires the border router to have two interfaces: A downstream interface
to run 6LoWPAN on and an IPv6 uplink.

This example comes with support for three uplink types pre-configured:

 - [`ethos`](https://api.riot-os.org/group__drivers__ethos.html) (default)
 - [`slip`](https://tools.ietf.org/html/rfc1055)
 - `wifi`
 - `cdc-ecm`
 - `ethernet`

For `native` the host-facing [`netdev_tap`](https://api.riot-os.org/netdev__tap_8h.html) device
is configured, providing connectivity via a TAP interface to the RIOT instance.
On the node-facing side [`socket_zep`](https://api.riot-os.org/group__drivers__socket__zep.html)
is used to simulate a IEEE 802.15.4 network.

To select an uplink, set the UPLINK environment variable. For instance, use `UPLINK=slip`
for a SLIP uplink.

`ethos` and `slip` will make use of the existing serial interface that is used for the
RIOT shell to provide an upstream interface. Your computer will act as the upstream
router, stdio is multiplexed over the same line. With `UPLINK=slip`, this can be
disabled with `SLIP_STDIO=0`. The SLIP line is then used only for the network,
and the default stdio and terminal of the board are used instead.

The `wifi` uplink will connect to an existing WiFi (IEEE 802.11) network.
The network must provide a DHCPv6 server that supports prefix delegation (IA_PD) when
`PREFIX_CONF=dhcpv6` is set (default).

Use `WIFI_SSID="SSID" WIFI_PASS="password"` in your `make` command to set your WiFi's
credentials. You can alternatively edit the `Makefile`.

Currently, `wifi` requires an esp8266, esp32, esp32s2, esp32s3, esp32c3 or esp32c6
for the border router and will default to using `esp_now` for the downlink interface.
Note: The channel used for the `esp_now` downlink must be the same as the channel
used for the `wifi` uplink. Use `ESP_NOW_CHANNEL` in `CFLAGS` to define it.

On ESP32-C6, the integrated IEEE 802.15.4 radio can be used as
downlink interface instead of `esp_now` by setting `DOWNLINK=ieee802154`, for
example:

    BOARD=esp32c6-devkit UPLINK=wifi DOWNLINK=ieee802154 \
    WIFI_SSID="SSID" WIFI_PASS="password" make -C examples/networking/gnrc/border_router flash term

The WiFi uplink and the IEEE 802.15.4 downlink then share the radio of the SoC.

### Two-chip border router with SLIP

With `DOWNLINK=slip`, a SLIP interface is used as downlink instead of a radio.
This allows two-chip border routers, where an MCU with the uplink, e.g. WiFi,
is connected via SLIP to a second MCU with an IEEE 802.15.4 radio, which runs
this example with `UPLINK=slip` as 6LoWPAN border router, e.g. an ESP32-S3
with WiFi coupled with an ESP32-H2. The second MCU uses `SLIP_STDIO=0`. On
boards with `stdio_uart`, SLIP uses `UART_DEV(1)` by default on both MCUs, so
that stdio remains on `UART_DEV(0)`.

Both nodes use `PREFIX_CONF=auto_subnets`. The upstream router has to advertise
a prefix that is large enough for both subnets, e.g. a /62 split into a /63 for
the SLIP link and a /64 for the 6LoWPAN network. A Linux router needs
`accept_ra=2` and `accept_ra_rt_info_max_plen=64` on its interface to accept
the routes to the subnets.

    BOARD=<uplink board> UPLINK=wifi DOWNLINK=slip PREFIX_CONF=auto_subnets \
    WIFI_SSID="SSID" WIFI_PASS="password" make -C examples/networking/gnrc/border_router flash term

    BOARD=<802.15.4 board> UPLINK=slip SLIP_STDIO=0 PREFIX_CONF=auto_subnets \
    make -C examples/networking/gnrc/border_router flash term

### Connection sharing with host

If the host (Linux) computer has an IPv6 uplink that can be shard with the RIOT border
router to provide it with an uplink.

This requires the host network to be bridged with the TAP network by connecting it to
the TAP bridge:

    sudo dist/tools/tapsetup/tapsetup -u eno1

where `eno1` is the host's uplink interface.

Then specify `REUSE_TAP=1` when building / running the border router application.
This works with both `native` and the `ethos` uplink.

## Setup

To compile and flash the application to your board, use the following command.
Optionally, you can specify the `UPLINK`, default is `ethos`.

```bash
UPLINK=ethos make clean all flash
```

If you want to use DHCPv6 instead of UHCP compile with the environment variable
`PREFIX_CONF` set to dhcpv6

```bash
PREFIX_CONF=dhcpv6 make all flash
```

### Optional: DHCPv6 via KEA
This functionality works only on Linux machines.

If you want to use DHCPv6, you also need a DHCPv6 server configured for prefix
delegation from the interface facing the border router. With the [KEA] DHCPv6
server e.g. you can use the following configuration:

```json
"Dhcp6":
{
  "interfaces-config": {
    "interfaces": [ "tap0" ]
  },
  ...
  "subnet6": [
  {    "interface": "tap0",
       "subnet": "2001:db8::/16",
       "pd-pools": [ { "prefix": "2001:db8::",
                       "prefix-len": 16,
                       "delegated-len": 64 } ] }
  ]
  ...
}
```

Note that when working with TAP interfaces you might need to restart your DHCPv6
server once *after* you started the border router application (see below), since
Linux might not recognize the interface as connected.

[KEA]: https://kea.isc.org/

## Usage

Once compiled and flashed run:

```bash
make term
```

When using `ethos` (`tap`) or `slip` (`tun`) as uplink, this will execute the necessary commands to setup the interface and configure the Border Router.
Notice that this will also configure `2001:db8::/64` as a prefix.
This prefix should be announced to other motes through the wireless interface.

As said previously, `ethos` and `slip` allow to send IP packets and shell commands.
This is done through the same serial interface.
By typing `help` you will get the list of available shell commands.

At this point you should be able to ping motes using their global address.
For instance, if you use the [`gnrc_networking`](https://github.com/RIOT-OS/RIOT/tree/master/examples/networking/gnrc/networking) example on the mote, you can
ping it from your machine with:

```
> ping 2001:db8:0:1234:0:567:8:1
```

Just replace this address by your mote's address.
Using `ifconfig` on the shell of your mote shows you the addresses of your
mote, for instance:

```
Iface  7   HWaddr: 59:72  Channel: 26  NID: 0x23
            Long HWaddr: 5a:46:10:6e:f2:f5:d9:72
            TX-Power: 0dBm  State: IDLE  max. Retrans.: 3  CSMA Retries: 4
            AUTOACK  CSMA  MTU:1280  HL:64  6LO  RTR  RTR_ADV  IPHC
            Source address length: 8
            Link type: wireless
            inet6 addr: ff02::1/128  scope: local [multicast]
            inet6 addr: fe80::5846:106e:f2f5:d972/64  scope: local
            inet6 addr: ff02::1:fff5:d972/128  scope: local [multicast]
            inet6 addr: 2001:db8::5846:106e:f2f5:d972/64  scope: global
            inet6 addr: ff02::2/128  scope: local [multicast]
```

The script also sets up a ULA (Unique Local Address) address on your
Linux `tap/tun` network interface.
You can check your ULA on your PC with `ip address` Linux command.
On this example, such address can be pinged from 6lo motes:

```
> ping fd00:dead:beef::1
```

Thus far, IPv6 communication with between your PC and your motes is enabled.

### Simulated network with native

On native a IEEE 802.15.4 network is simulated by encapsulating 802.15.4 frames
inside UDP packets. For this the `socket_zep` modules is used both on the border
router and on the virtual mote.

The UDP packets are sent to a dispatcher which forwards them to all other nodes.
By default a simple dispatcher is provided that will forward every packet to
every node (perfect broadcast), but it can be replaced by the user with alternative
dispatchers to simulate more advanced topologies.

# gnrc_border_router with manual config
You can use `ethos` as a standalone driver, if you want to setup the BR manually.

## Setup
To select ethos as the serial driver, be sure that the `Makefile`
has the following:

```make
ifeq (,$(filter native native32 native64,$(BOARD)))
USEMODULE += stdio_ethos
CFLAGS += '-DETHOS_UART=UART_DEV(0)' -DETHOS_BAUDRATE=115200
FEATURES_REQUIRED += periph_uart
endif
# include UHCP client
USEMODULE += gnrc_uhcpc
```

You'll need IPv6 access to the nodes attached to the BR from your Linux PC.
To do this, it is necessary to add a `tap` interface.
As an example, you can do it as follows:

```bash
sudo ip tuntap add tap0 mode tap user ${USER}
```

This will setup your `tap` interface.
Then configure it to route the packets coming from your 6lo network:

```bash
sudo ip link set tap0 up
sudo ip a a 2001:db8::1/48 dev tap0
sudo ip r d 2001:db8::/48 dev tap0
sudo ip r a 2001:db8::2 dev tap0
sudo ip r a 2001:db8::/48 via 2001:db8::2 dev tap0
```

Please note that the prefix `2001:db8::` is used as an example.

Then you can flash the `gnrc_border_router` example on your board:

```bash
make clean all flash
```

On this RIOT BR two interfaces are present.
A wired interface represents the serial link between Linux and your mote.
A wireless interface represents the 802.15.4 radio link.
In order to route packets between this two interfaces,
you can do the following:

```
> ifconfig 6 add 2001:db8::2/48
> ifconfig 5 add 2001:db8::3/64
> fibroute add :: via <link-local of tap> dev 6
```

By adding the address to the wireless interface the prefix will be
disseminated.
This prefix will be automatically added by the motes in the radio range.

## Usage
Run ethos by choosing a serial interface according to your board.
For instance `/dev/ttyUSB*` or `/dev/ttyACM*`.

```bash
sudo ./ethos tap0 /dev/ttyACM0
```

Now, you should be able to ping your nodes.
Use the global address starting by your prefix, on our case `2001:db8::`:

```
> ping 2001:db8:0:1234:0:567:8:1
```
