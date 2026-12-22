#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Luis A. Ruiz <luisan00@hotmail.com>
# SPDX-License-Identifier: LGPL-2.1-only

import os
import select
import socket
import sys
from testrunner import run

# CONFIG_IEEE802154_DEFAULT_MAX_FRAME_RETRANS
MAX_FRAME_RETRANS = 4
IEEE802154_FRAME_LEN_MAX = 127
ZEP_DATA_HEADER_SIZE = 32
RCVBUF_LEN = ZEP_DATA_HEADER_SIZE + IEEE802154_FRAME_LEN_MAX
DST = "02:00:00:00:00:00:00:01"


def get_fcs(data):
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0x8408 if crc & 1 else 0)
    return crc.to_bytes(2, "little")


def get_ack(packet):
    """Get the ZEP packet with the ACK for the frame in the packet."""
    seq = packet[ZEP_DATA_HEADER_SIZE + 2]
    ack = bytes([0x02, 0x00, seq])
    ack += get_fcs(ack)
    # the last byte of the header is the length of the frame
    return packet[:ZEP_DATA_HEADER_SIZE - 1] + bytes([len(ack)]) + ack


def check_retrans(child, sock, received=0):
    """Check that the reported transmissions were received, and nothing else."""
    child.expect(r"Retransmission attempts: (\d+)\r\n")
    retrans = int(child.match.group(1))
    for _ in range(received, 1 + retrans):
        sock.recv(RCVBUF_LEN)
    assert not select.select([sock], [], [], 0)[0]
    return retrans


def testfunc(child, sock):
    child.expect_exact("Initialization successful - starting the shell now")

    # nobody sends an ACK
    child.sendline(f"txtsnd {DST} 10")
    child.expect_exact("No ACK")
    assert check_retrans(child, sock) == MAX_FRAME_RETRANS

    # broadcast frames don't request an ACK
    child.sendline("txtsnd ff:ff 10")
    child.expect_exact("Tx complete")
    assert check_retrans(child, sock) == 0

    # only the third transmission gets an ACK. It is lost if it arrives before
    # the radio listens or after the ACK timeout, then try again
    for _ in range(10):
        child.sendline(f"txtsnd {DST} 10")
        for _ in range(3):
            packet, addr = sock.recvfrom(RCVBUF_LEN)
        sock.sendto(get_ack(packet), addr)
        tx_complete = child.expect_exact(["No ACK", "Tx complete"])
        retrans = check_retrans(child, sock, received=3)
        if tx_complete:
            break
    assert tx_complete
    assert retrans >= 2


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        sock.settimeout(10)
        # IPv4 as Murdock doesn't support IPv6. The node binds to any free port
        os.environ["ZEP_IP"] = "[127.0.0.1]:0,[127.0.0.1]"
        os.environ["ZEP_PORT_BASE"] = str(sock.getsockname()[1])
        sys.exit(run(lambda child: testfunc(child, sock)))
