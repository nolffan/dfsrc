#!/usr/bin/env python3
"""dfmaster.py -- a master server for Delta Force: Black Hawk Down.

A small replacement of the NovaWorld services that the game uses, for the
modern build (docs/MULTIPLAYER.md). Python 3, the standard library only.
One UDP port (default 7597) does all of this:

* The NovaWorld gate. A game that hosts on "NovaWorld" asks the gate
  (novaworld.net:7597 in retail) for the address where it posts its
  reports. The request and the reply are GATEAPI texts (gateapi.c). The
  reply gives this server as the post address.
* The reports of the servers. A server sends a text report ("<key>
  ServerName = ... Port = -1 ...", serverstat.cpp ServerReport) from its
  game socket each 30 seconds or so. This server keeps the address and
  the port of each one. A report that ends with "DELETE" removes it.
* The list (message 0x10f0 -> 0x10f1, only the modern build sends it).
  A client that searches for games asks for the list from its game
  socket. The reply gives the address and the port of each server; the
  client then sends its search request (0x1010) to each one.
* The NAT help. For each server of a list, this server sends the echo
  request (0x1071) of the server, with the address of the client. The
  server then sends a datagram to the client (0x1072). Thus a server
  behind a NAT can get the search request of the client.

Usage:
    tools/dfmaster.py [--port 7597] [--bind 0.0.0.0] [--public-addr A.B.C.D]
                      [--expire 600] [--log FILE]
    tools/dfmaster.py --query HOST[:PORT]      print the servers of a master
"""

import argparse
import re
import socket
import struct
import sys
import time

DEFAULT_PORT = 7597

# --- the CRC and the datagrams of the network library (socket.cpp) --------

CRC_TABLE = []
for _i in range(256):
    _c = _i << 24
    for _ in range(8):
        _c = ((_c << 1) ^ 0x04C11DB7) if _c & 0x80000000 else (_c << 1)
    CRC_TABLE.append(_c & 0xFFFFFFFF)


def crc32(data):
    crc = 0xFFFFFFFF
    for c in data:
        crc = ((crc << 8) & 0xFFFFFFFF) ^ CRC_TABLE[((crc >> 24) ^ c) & 0xFF]
    return crc


def frame(data):
    """A datagram with the header of 4 bytes (socket_Send, gate_Pack)."""
    data = bytearray(data)
    crc = crc32(data)
    if len(data) < 32:
        bits = crc
    else:
        bits = 0
        for i in range(32):
            c = data[i]
            bits |= (c & 1) << i
            data[i] = (c & 0xFE) | ((crc >> i) & 1)
    return struct.pack('<I', bits) + bytes(data)


def unframe(pkt):
    """The data of a datagram (socket_Receive, gate_Unpack), or None."""
    if len(pkt) < 5:
        return None
    w0 = struct.unpack_from('<I', pkt, 0)[0]
    if w0:
        hdr, word = 4, w0
    else:
        if len(pkt) < 13:
            return None
        hdr, word = pkt[9], struct.unpack_from('<I', pkt, 4)[0]
        if hdr != 12 or pkt[8] & 1:        # compressed: not supported
            return None
    data = bytearray(pkt[hdr:])
    if len(data) >= 32:
        bits = 0
        for i in range(32):
            c = data[i]
            bits |= (c & 1) << i
            data[i] = (c & 0xFE) | ((word >> i) & 1)
        word = bits
    if crc32(data) != word:
        return None
    return bytes(data)


# --- the GATEAPI coding (gateapi.c gate_Encode, gate_Decode) ---------------

GATE_MUL = 0x4B05731


def _key_hash(key):
    return sum(c * c + i for i, c in enumerate(key)) + len(key) + 50


class _Rand:
    def __init__(self, seed):
        self.v = seed & 0xFFFFFFFF

    def next(self):
        self.v = (GATE_MUL * self.v + 1) & 0xFFFF
        return self.v


def _gate_start(key):
    r = _Rand(_key_hash(key))
    a = r.next() & 0xFF
    b = r.next() & 0xFF
    odd = r.next() & 1
    return r, a, b, odd


def gate_encode(buf, key=b'GATEAPI'):
    buf = bytearray(buf)
    r, a, b, odd = _gate_start(key)
    n = len(buf)
    for i in range(n):
        buf[i] = (buf[i] + key[i % len(key)]) & 0xFF
    if odd:
        buf.reverse()
    for i in range(n):
        buf[i] = (buf[i] + i + a) & 0xFF
        a = (a + b) & 0xFF
    for i in range(n):
        buf[i] = (buf[i] + r.next()) & 0xFF
    return bytes(buf)


def gate_decode(buf, key=b'GATEAPI'):
    buf = bytearray(buf)
    r, a, b, odd = _gate_start(key)
    n = len(buf)
    for i in range(n):
        buf[i] = (buf[i] - r.next()) & 0xFF
    for i in range(n):
        buf[i] = (buf[i] - i - a) & 0xFF
        a = (a + b) & 0xFF
    if odd:
        buf.reverse()
    for i in range(n):
        buf[i] = (buf[i] - key[i % len(key)]) & 0xFF
    return bytes(buf)


# --- the messages ---------------------------------------------------------

MSG_LIST = 0x10F0          # client -> master: the list, please
MSG_LIST_REPLY = 0x10F1    # master -> client: <count> then <addr, port, 0>
MSG_INFO = 0x10F2          # client -> master: the list as text
MSG_INFO_REPLY = 0x10F3
MSG_ECHO = 0x1071          # master -> server (netsock_Echo)
ECHO_SIZE = 0x30
LIST_MAX = 100             # entries in one reply


def _printable(b):
    return all(32 <= c < 127 or c in (9, 10, 13) for c in b)


class Master:
    def __init__(self, sock, public_addr, expire, log):
        self.sock = sock
        self.public_addr = public_addr
        self.expire = expire
        self.log = log
        self.servers = {}          # (ip, port) -> dict

    def say(self, text):
        line = time.strftime('%H:%M:%S ') + text
        print(line, flush=True)
        if self.log:
            with open(self.log, 'a') as f:
                f.write(line + '\n')

    def send(self, data, addr):
        try:
            self.sock.sendto(data, addr)
        except OSError as e:
            self.say('send to %s:%d: %s' % (addr[0], addr[1], e))

    def my_addr(self, peer):
        if self.public_addr:
            return self.public_addr
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            s.connect(peer)
            return s.getsockname()[0]
        finally:
            s.close()

    def purge(self):
        now = time.time()
        for k in [k for k, v in self.servers.items() if now - v['seen'] > self.expire]:
            self.say('server %s:%d expired' % k)
            del self.servers[k]

    # a datagram
    def handle(self, pkt, peer):
        data = unframe(pkt)
        if data is None:
            return
        if len(data) >= 4:
            mtype, msize = struct.unpack_from('<HH', data, 0)
            if mtype == MSG_LIST and msize == len(data):
                return self.list_reply(peer)
            if mtype == MSG_INFO and msize == len(data):
                return self.info_reply(peer)
            if mtype in (0x1072, 0x40):
                return
        if _printable(data) and ' = ' in data.decode('latin-1'):
            return self.report(data.decode('latin-1'), peer)
        text = gate_decode(data)
        if text.endswith(b'\0') and _printable(text[:-1]):
            return self.gate(text[:-1].decode('latin-1'), peer)

    # the NovaWorld gate: where to post the reports
    def gate(self, key, peer):
        me = self.my_addr(peer)
        lobby = key.split(':')[0] or 'bhd'
        reply = ('VAR POSTIPADDRESS %s\r\nVAR POSTIPPORT %d\r\n'
                 'VAR CUS %s\r\nVAR PVT %s\r\n' %
                 (me, self.sock.getsockname()[1], lobby, lobby))
        self.say('gate: %s:%d asked with key "%s"' % (peer[0], peer[1], key))
        self.send(frame(gate_encode(reply.encode('latin-1') + b'\0')), peer)

    # the report of a server
    def report(self, text, peer):
        fields = dict(re.findall(r'(\w+) = (\S*)', text))
        key = text.split(' ', 1)[0]
        if text.rstrip().endswith('DELETE'):
            if self.servers.pop(peer, None) is not None:
                self.say('server %s:%d closed' % peer)
            return
        if 'ServerName' not in fields:
            return
        new = peer not in self.servers
        fields['lobby'] = key
        fields['seen'] = time.time()
        self.servers[peer] = fields
        if new:
            self.say('server %s:%d "%s" %s %s players %s/%s' % (
                peer[0], peer[1], fields.get('ServerName', '').replace('+', ' '),
                fields.get('GameType', ''), fields.get('MissionName', '').replace('+', ' '),
                fields.get('Players', '?'), fields.get('MaxPlayers', '?')))

    # the list for a client, and the echo of each server to it
    def list_reply(self, peer):
        self.purge()
        entries = list(self.servers.items())
        self.say('list: %s:%d gets %d server(s)' % (peer[0], peer[1], len(entries)))
        for i in range(0, max(len(entries), 1), LIST_MAX):
            part = entries[i:i + LIST_MAX]
            body = b''.join(socket.inet_aton(ip) + struct.pack('<HH', port, 0)
                            for (ip, port), _ in part)
            msg = struct.pack('<HHI', MSG_LIST_REPLY, 8 + len(body), len(part)) + body
            self.send(frame(msg), peer)
        for (ip, port), f in entries:
            try:
                key = int(f.get('GameServerBaffleKey', '0'))
            except ValueError:
                continue
            echo = struct.pack('<HH4shxxi', MSG_ECHO, ECHO_SIZE, socket.inet_aton(peer[0]),
                               peer[1] - 0x10000 if peer[1] >= 0x8000 else peer[1], key)
            self.send(frame(echo.ljust(ECHO_SIZE, b'\0')), (ip, port))

    # the list as text (--query)
    def info_reply(self, peer):
        self.purge()
        lines = []
        for (ip, port), f in self.servers.items():
            lines.append('%s:%d\t%s\t%s\t%s\t%s/%s\t%s' % (
                ip, port, f.get('ServerName', '').replace('+', ' '), f.get('GameType', ''),
                f.get('MissionName', '').replace('+', ' '), f.get('Players', '?'),
                f.get('MaxPlayers', '?'),
                f.get('lobby', '')))
        body = '\n'.join(lines).encode('latin-1')[:1300]
        self.send(frame(struct.pack('<HH', MSG_INFO_REPLY, 4 + len(body)) + body), peer)


def serve(args):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((args.bind, args.port))
    m = Master(sock, args.public_addr, args.expire, args.log)
    m.say('dfmaster: UDP %s:%d' % (args.bind, args.port))
    while True:
        try:
            pkt, peer = sock.recvfrom(0x10000)
        except ConnectionResetError:
            continue
        try:
            m.handle(pkt, peer)
        except Exception as e:          # one bad datagram must not stop it
            m.say('error from %s:%d: %r' % (peer[0], peer[1], e))


def query(target):
    host, _, port = target.partition(':')
    addr = (socket.gethostbyname(host), int(port or DEFAULT_PORT))
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.settimeout(3)
    sock.sendto(frame(struct.pack('<HH', MSG_INFO, 4)), addr)
    try:
        pkt, _ = sock.recvfrom(0x10000)
    except socket.timeout:
        print('no answer from %s:%d' % addr, file=sys.stderr)
        return 1
    data = unframe(pkt)
    if not data or struct.unpack_from('<H', data, 0)[0] != MSG_INFO_REPLY:
        print('bad answer', file=sys.stderr)
        return 1
    print(data[4:].decode('latin-1') or '(no servers)')
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--port', type=int, default=DEFAULT_PORT)
    ap.add_argument('--bind', default='0.0.0.0')
    ap.add_argument('--public-addr', help='the address that the gate gives for the reports '
                    '(default: the local address of the route to the game)')
    ap.add_argument('--expire', type=int, default=600,
                    help='seconds after the last report that a server is removed')
    ap.add_argument('--log', help='also write the log to this file')
    ap.add_argument('--query', metavar='HOST[:PORT]', help='print the servers of a master')
    args = ap.parse_args()
    if args.query:
        return query(args.query)
    serve(args)


if __name__ == '__main__':
    sys.exit(main())
