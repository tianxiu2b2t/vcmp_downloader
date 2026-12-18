#!/usr/bin/env python3
"""Decode a tcpdump -x text capture of VC:MP 0.4.7.0 UDP traffic.

Usage: python3 parse_0470_pcap.py <capture.txt> [--server-port PORT]

The 0.4.7.0 socket layer wraps every UDP datagram after OPEN_CONNECTION_REPLY_2 in
an 8-byte header plus bit-shifted zlib data. This script tries that decoder; if it
does not apply (e.g. 0.4.7.1/04rel004/04rel006 captures) it prints the raw head.
"""
import argparse
import re
import struct
import zlib


def parse_capture(path):
    pkts = []
    meta = None
    cur = None
    for line in open(path, 'r', errors='replace'):
        if 'IP ' in line and 'UDP' in line and '> ' in line:
            if cur is not None:
                pkts.append((meta, cur))
            meta = line.strip()
            cur = bytearray()
            continue
        m = re.match(r'\s*0x[0-9a-f]+:\s+(.*)$', line)
        if m and cur is not None:
            try:
                cur += bytes.fromhex(re.sub(r'\s+', '', m.group(1)))
            except ValueError:
                pass
    if cur is not None:
        pkts.append((meta, cur))
    return pkts


def decode_0470(payload):
    if len(payload) < 10:
        return None
    try:
        w1 = struct.unpack('>I', payload[0:4])[0]
        w2 = struct.unpack('>I', payload[4:8])[0]
        orig_len = w1 * 2 + ((payload[4] & 0x80) >> 7)
        comp_len = (w2 & 0x7fffffff) * 4 + ((payload[8] & 0xc0) >> 6)
        if orig_len == 0 or comp_len < 2 or comp_len + 9 > len(payload):
            return None
        comp = bytearray(comp_len)
        for i in range(comp_len):
            comp[i] = ((payload[8 + i] & 0x3f) << 2) | (
                (payload[9 + i] & 0xc0) >> 6 if 9 + i < len(payload) else 0)
        out = zlib.decompress(bytes(comp))
        if len(out) != orig_len:
            return None
        return out
    except Exception:
        return None


def payload_from_packet(pkt):
    if len(pkt) < 20 or (pkt[0] >> 4) != 4:
        return None
    ihl = (pkt[0] & 0x0f) * 4
    if len(pkt) < ihl + 8:
        return None
    udp_len = struct.unpack('>H', pkt[ihl + 4:ihl + 6])[0]
    end = min(len(pkt), ihl + udp_len)
    return pkt[ihl + 8:end]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('capture')
    ap.add_argument('--server-port', type=int, default=None)
    ap.add_argument('--max-hex', type=int, default=32)
    args = ap.parse_args()
    pkts = parse_capture(args.capture)
    print('packets:', len(pkts))
    for i, (meta, pkt) in enumerate(pkts):
        m = re.search(r'IP (\S+) > (\S+): UDP, length (\d+)', meta or '')
        if not m:
            continue
        payload = payload_from_packet(pkt)
        if payload is None:
            continue
        direction = ''
        if args.server_port:
            try:
                sport = int(m.group(1).rsplit('.', 1)[1])
            except Exception:
                sport = -1
            try:
                dport = int(m.group(2).rsplit('.', 1)[1])
            except Exception:
                dport = -1
            direction = 'S->C' if sport == args.server_port else ('C->S' if dport == args.server_port else '')
        out = decode_0470(payload)
        if out is not None:
            head = out[:args.max_hex].hex()
            print('%3d %-3s raw=%4d dec=%4d id=%s head=%s' % (
                i, direction, len(payload), len(out), hex(out[0]) if out else '-', head))
        else:
            print('%3d %-3s raw=%4d rawhead=%s' % (
                i, direction, len(payload), payload[:args.max_hex].hex()))


if __name__ == '__main__':
    main()
