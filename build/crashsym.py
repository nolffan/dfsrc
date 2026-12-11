#!/usr/bin/env python3
"""Give the function of each address of the crash log (src/dfsrc/dfsrc_crash.h).

    build/crashsym.py <dfsrc.log> [<dfbhd.map>]

The map defaults to dfbhd.map beside the log (build/variant.sh puts it in
the game directory). Each line of the log with an address of the code
(`at 0x...`, `eip ...`, `stack +...: ...`) gets the function that holds
it and the offset in it.
"""
import bisect, os, re, sys

log = sys.argv[1]
mapf = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(log) or '.', 'dfbhd.map')
syms = []
for line in open(mapf, errors='replace'):
    m = re.match(r'\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)', line)
    if m:
        syms.append((int(m.group(2), 16), m.group(1), m.group(3)))
syms.sort()
addrs = [s[0] for s in syms]


def name(a):
    i = bisect.bisect_right(addrs, a) - 1
    if i < 0:
        return '?'
    s = syms[i]
    return '%s+0x%x (%s)' % (s[1], a - s[0], s[2])


for line in open(log, errors='replace'):
    line = line.rstrip('\n')
    m = re.search(r'(?:CRASH: exception \S+ at 0x|eip |stack \+[0-9a-f]+: |by 0x)([0-9a-f]{8})', line)
    if m and 'crash' in line:
        print(line, '  ', name(int(m.group(1), 16)))
    elif 'crash' in line:
        print(line)
