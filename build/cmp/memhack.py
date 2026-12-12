#!/usr/bin/env python3
"""Change bytes of the running game (a test hack of build/run.sh: the step
`patch <pattern> <replacement>`).

    memhack.py <exe> <pattern> <replacement>     (fd 3: /proc/<pid>/mem, open for write)

The pattern and the replacement are hex text of the same length, without
spaces; `??` in the pattern is any byte, `??` in the replacement keeps the
byte. The script finds the pattern in the loaded image of <exe> (the
headers give the base and the size). The pattern must occur one time.
Only an ancestor of the game can open its memory (Yama ptrace_scope 1):
run.sh opens fd 3, and this script inherits it.
"""
import os
import re
import struct
import sys

exe, pat, rep = sys.argv[1:4]
if len(pat) != len(rep) or len(pat) % 2:
    sys.exit('memhack.py: the pattern and the replacement must have the same even length')
d = open(exe, 'rb').read(0x400)
pe = struct.unpack_from('<I', d, 0x3c)[0]
base, size = struct.unpack_from('<I', d, pe + 0x34)[0], struct.unpack_from('<I', d, pe + 0x50)[0]
img = b''
for off in range(0, size, 0x1000):
    try:
        img += os.pread(3, 0x1000, base + off)
    except OSError:
        img += b'\0' * 0x1000
rx = b''.join(b'.' if pat[i:i + 2] == '??' else re.escape(bytes.fromhex(pat[i:i + 2]))
              for i in range(0, len(pat), 2))
hits = [m.start() for m in re.finditer(rx, img, re.S)]
if len(hits) != 1:
    sys.exit('memhack.py: the pattern occurs %d times' % len(hits))
at = hits[0]
for i in range(0, len(rep), 2):
    if rep[i:i + 2] != '??':
        os.pwrite(3, bytes.fromhex(rep[i:i + 2]), base + at + i // 2)
print('memhack.py: patched 0x%x' % (base + at))
