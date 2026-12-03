@defgroup   sys_shell_commands_udp UDP shell command
@ingroup    sys_shell_commands
@brief      Generic UDP shell command for any supported network stack
@{

```
> udp [send|server]
```

This command can be used with any network stack in RIOT that offers a @ref net_sock_udp
interface. Examples include @ref net_gnrc and @ref pkg_lwip.

# UDP Client

Module. Add `USEMODULE += shell_cmd_udp` to your application Makefile.

It is automatically selected with `USEMODULE += shell_cmds_default`
if @ref net_sock_udp (`USEMODULE += sock_udp`) is available in your build.

## Send UDP Datagrams

```
> udp send [-b] <addr>:<dst_port> <data> [-p <src_port>] [<num> [<delay>]]
```

Send `<num>` UDP datagrams to `<addr>:<dst_port>` at the interval specified in `<delay>`
(in microseconds).
If the optional parameter `-b` is given, `<data>` is interpreted as hexadecimal digits,
otherwise `<data>` is interpreted as a text string.
The optional parameter `-p <src_port>` sets the source port for the UDP datagram.

`<num>` and `<delay>` are only supported if @ref sys_ztimer is available
(e.g., via `USEMODULE += ztimer_usec` or `USEMODULE += ztimer_msec`).

Note that the shell buffer size may limit the input length (`SHELL_DEFAULT_BUFSIZE`
defaults to 128 bytes).


## Generate UDP Payload

Add `USEMODULE += shell_cmd_udp_send_generated` to your application Makefile.

With that, the `udp send` command can be provided with the optional parameter `-d`.

```
> udp send [-b] <addr>:<dst_port> {-d <data-len>|<data>} [-p <src_port>] [<num> [<delay>]]
```

If the optional parameter `-d` is given, a generated number of `<data-len>` bytes is sent and
`<data>` is not needed.
`-d` and `-b` are mutually exclusive.

# UDP Server

Module. Add `USEMODULE += shell_cmd_udp_server` to your application Makefile.

## Start UDP Server

```
> udp server start <port> [-s]
```

Start a UDP server listening on `<port>` on any interface in a separate thread.
Without the optional `-s` flag, the server will print the sender and a hexdump of the
UDP payload when it receives a UDP packet. With `-s`, it only prints
"Packets received: `<count>`", with `<count>` being the number of packets that the server received
up to that point since it was started.

# Stop UDP server

```
> udp server stop
```

Stop running the UDP server that was started with `udp server start`.

@}
