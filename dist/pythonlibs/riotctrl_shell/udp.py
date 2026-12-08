# SPDX-FileCopyrightText: 2020 Freie Universität Berlin
# SPDX-FileCopyrightText: 2026 TU Dresden
# SPDX-License-Identifier: LGPL-2.1-only

"""
UDP-related shell interactions

Defines UDP-related shell command interactions
"""

import math
import re
from typing import Optional, Union

import pexpect

from riotctrl.shell import ShellInteraction, ShellInteractionParser

__author__ = "Martine S. Lenders <martine.lenders@tu-dresden.de>"

# ==== Parsers ====


class UDPClientSendParser(ShellInteractionParser):
    """
    Shell interaction parser for `shell_cmd_udp`
    """

    def __init__(self):
        self.success_c = re.compile(
            r"Success:\s+sen[td]\s+"
            r"(?P<payload_len>\d+)\s+"
            r"byte(\(s\))?\s+(over\s+UDP\s+)?to\s+"
            r"(?P<dst>(\[(?P<ipv6>[0-9a-f:]+(%\S+)?)\])|[0-9.]+):"
            r"(?P<dport>\d+)(\s+from\s+port\s+(?P<sport>\d+))?$"
        )

    def parse(self, cmd_output: str):
        """
        Parses output of UDP::udp_client_send()

        >>> parser = UDPClientSendParser()
        >>> res = parser.parse("Success: send 12 byte to [fe80::1%2]:1337  \\n"
        ...                    "Success: sent 5 byte(s) to [abcd::2]:52\\n"
        ...                    "Success: sent 8 byte(s) to [abc::1]:42 from port 22\\n")
        >>> len(res)
        3
        >>> sorted(res[0])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> sorted(res[1])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> sorted(res[2])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> res[0]["payload_len"], res[1]["payload_len"], res[2]["payload_len"]
        (12, 5, 8)
        >>> res[0]["dst"], res[1]["dst"], res[2]["dst"]
        ('fe80::1%2', 'abcd::2', 'abc::1')
        >>> res[0]["dport"], res[1]["dport"], res[2]["dport"]
        (1337, 52, 42)
        >>> res[0]["sport"], res[1]["sport"], res[2]["sport"]
        (None, None, 22)
        >>> res = parser.parse("Just some non-sense output...\\n"
        ...                    "what happens if we have an error?\\n")
        >>> res
        []
        >>> res = parser.parse("Success: send 12 byte to 192.168.1.42:8080  \\n"
        ...                    "Success: sent 5 byte(s) to 5.6.7.8:2333\\n"
        ...                    "Success: sent 8 byte(s) to 5.6.7.9:80 from port 81\\n")
        >>> len(res)
        3
        >>> sorted(res[0])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> sorted(res[1])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> sorted(res[2])
        ['dport', 'dst', 'payload_len', 'sport']
        >>> res[0]["payload_len"], res[1]["payload_len"], res[2]["payload_len"]
        (12, 5, 8)
        >>> res[0]["dst"], res[1]["dst"], res[2]["dst"]
        ('192.168.1.42', '5.6.7.8', '5.6.7.9')
        >>> res[0]["dport"], res[1]["dport"], res[2]["dport"]
        (8080, 2333, 80)
        >>> res[0]["sport"], res[1]["sport"], res[2]["sport"]
        (None, None, 81)
        """
        res = []
        for line in cmd_output.splitlines():
            m = self.success_c.search(line.strip())
            if m is not None:
                msg = m.groupdict()
                msg["payload_len"] = int(msg["payload_len"])
                msg["dport"] = int(msg["dport"])
                msg["sport"] = int(msg["sport"]) if msg["sport"] is not None else None
                if msg.get("ipv6"):
                    msg["dst"] = msg["ipv6"]
                msg.pop("ipv6", None)
                res.append(msg)
        return res


# ==== ShellInteractions ====


class UDPClient(ShellInteraction):
    """
    Shell interaction for `shell_cmd_udp`
    """

    ADDR_PORT_PAIR_FMT = {
        "ipv4": "{addr}:{port}",
        "ipv6": "[{addr}]:{port}",
    }

    def _fmt_payload(self, payload: Union[str, bytes]) -> tuple[str, str]:
        if isinstance(payload, bytes):
            return "-b ", f'"{payload.hex()}"'
        return "", f'"{payload}"'

    @ShellInteraction.check_term
    def udp_client_send(
        self,
        dest_addr: str,
        dest_port: Union[str, int],
        payload: Union[str, bytes],
        source_port: Optional[int] = None,
        count: Optional[int] = None,
        delay_us: Optional[int] = None,
        async_: bool = False,
    ):
        # delay_us may only be not None when count is also not None
        # (count is None) -> (delay is None) == (count is not None) -> (delay is None)
        assert count is not None or delay_us is None
        port_str = ""
        if source_port is not None:
            port_str = f" -p {source_port}"
        delay_str = ""
        if count is not None:
            # wait 1 sec per message (+ .5 sec slack)
            timeout = count * 1.5
            delay_str = f" {count}"
        else:
            # wait 1 sec for output
            timeout = 1
        if delay_us is not None:
            delay_str = f" {count} {delay_us}"
            if delay_us > 0:
                # wait .5 sec more per message
                timeout = math.ceil((delay_us * count) / 1000000) + (5 * (count / 10))
            # else: timeout was set in `count is not None` branch
        if re.match(r"^\d+(\.\d+){3}$", str(dest_addr).strip()):
            # dest_addr is IPv4 address
            addr_type = "ipv4"
        else:
            addr_type = "ipv6"
        addr_port = self.ADDR_PORT_PAIR_FMT[addr_type].format(
            addr=dest_addr,
            port=dest_port,
        )
        flags, payload = self._fmt_payload(payload)
        res = self.cmd(
            f"udp send {flags}{addr_port} {payload}{port_str}{delay_str}",
            timeout=timeout,
            async_=async_,
        )
        if (
            "error:" in res.lower()
            or "usage:" in res.lower()
            or ("Error sending data" in res)
        ):
            raise RuntimeError(res)
        return res


class UDPClientSendGenerated(UDPClient):
    """
    Shell interaction for `shell_cmd_udp_send_generated`
    """

    def _fmt_payload(self, payload: Union[str, bytes, int]) -> tuple[str, str]:
        if isinstance(payload, int):
            return "", f"-d {payload:d}"
        return super()._fmt_payload(payload)

    def udp_client_send(
        self,
        dest_addr: str,
        dest_port: Union[str, int],
        payload: Union[str, int, bytes],
        source_port: Optional[int] = None,
        count: Optional[int] = None,
        delay_us: Optional[int] = None,
        async_: bool = False,
    ):
        return super().udp_client_send(
            dest_addr,
            dest_port,
            payload,
            source_port,
            count,
            delay_us,
            async_=async_,
        )


class UDPServer(ShellInteraction):
    """
    Shell interaction for `shell_cmd_udp_server`
    """

    @ShellInteraction.check_term
    def udp_server_start(
        self,
        port: Union[int, str],
        summarize: bool = False,
        timeout: int = -1,
        async_: bool = False,
    ):
        flags = ""
        if summarize:
            flags += " -s"
        res = self.cmd(
            f"udp server start {port}{flags}", timeout=timeout, async_=async_
        )
        if "Success:" not in res:
            raise RuntimeError(res)
        return res

    @ShellInteraction.check_term
    def udp_server_stop(self, timeout: int = -1, async_: bool = False):
        return self.cmd("udp server stop", timeout=timeout, async_=async_)

    def udp_server_check_output(self, count: int = 1, delay_us: int = 1000000):
        packets_lost = 0
        if delay_us > 0:
            timeout = (delay_us / 1000000) * 10
        else:
            timeout = 10
        for _ in range(count):
            exp = self.riotctrl.term.expect(
                [
                    pexpect.TIMEOUT,
                    r"Packets received:\s+\d",
                    r"Received UDP data from \[([0-9a-f:]+(%.+)?|[0-9.]+)\]:\d+",
                ],
                timeout=timeout,
            )
            if not exp:  # expect timed out
                packets_lost += 1
        return (packets_lost / count) * 100
