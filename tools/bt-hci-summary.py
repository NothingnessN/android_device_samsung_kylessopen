#!/usr/bin/env python3
"""Summarize a CM13 dumpsys bluetooth_manager BTSNOOP_LOG_SUMMARY privately.

Usage: python3 tools/bt-hci-summary.py path-to-private-dumpsys.txt
Prints only command/event metadata; no names, addresses, keys or raw payloads.
Does not connect to or change the device. dumpsys drains CM13's in-memory
summary ring; collect once and retain that private dump before parsing it.
"""
import base64
from collections import Counter
from pathlib import Path
import re
import struct
import sys
import zlib


def records(text):
    match = re.search(r'--- BEGIN:BTSNOOP_LOG_SUMMARY[^\n]*\n(.*?)--- END:BTSNOOP_LOG_SUMMARY', text, re.S)
    if not match:
        raise ValueError('No CM13 BTSNOOP_LOG_SUMMARY in input')
    raw = base64.b64decode(''.join(match[1].split()), validate=True)
    if len(raw) < 9 or raw[0] != 1:
        raise ValueError('Expected version 1 summary')
    data = zlib.decompress(raw[9:])
    offset = 0
    while offset < len(data):
        if len(data) - offset < 7:
            raise ValueError('Truncated record header')
        length, delta, kind = struct.unpack_from('<HIB', data, offset)
        offset += 7
        if length < 1 or offset + length - 1 > len(data):
            raise ValueError('Truncated record payload')
        packet = data[offset:offset + length - 1]
        offset += length - 1
        yield kind, delta, packet


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    counts = Counter()
    for kind, delta, p in records(Path(sys.argv[1]).read_text(errors='replace')):
        if kind == 0x20 and len(p) >= 3:
            opcode = int.from_bytes(p[:2], 'little')
            if opcode in (0x0401, 0x0402, 0x0c01):
                print(f'CMD opcode=0x{opcode:04x} bytes={p[2]} delta_ticks={delta}')
                counts[f'command_0x{opcode:04x}'] += 1
        elif kind == 0x10 and len(p) >= 2:
            event = p[0]
            counts[f'event_0x{event:02x}'] += 1
            if event in (0x0e, 0x0f) and len(p) >= 6:
                start = 3 if event == 0x0e else 4
                status = p[5] if event == 0x0e else p[2]
                opcode = int.from_bytes(p[start:start + 2], 'little')
                if opcode in (0x0401, 0x0402, 0x0c01):
                    print(f'REPLY event=0x{event:02x} opcode=0x{opcode:04x} status=0x{status:02x}')
            elif event == 1 and len(p) >= 3:
                print(f'INQUIRY_COMPLETE status=0x{p[2]:02x} delta_ticks={delta}')
            elif event in (2, 0x22, 0x2f) and len(p) >= 3:
                print(f'INQUIRY_RESULTS event=0x{event:02x} count={p[2]}')
    for key, count in sorted(counts.items()):
        print(f'{key}: {count}')


if __name__ == '__main__':
    main()
