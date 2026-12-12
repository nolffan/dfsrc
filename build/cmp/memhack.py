#!/usr/bin/env python3
"""Change bytes of the running game (a test hack of build/run.sh: the step
`patch <pattern> <replacement>`).

    memhack.py <exe> <pattern> <replacement>     (fd 3: /proc/<pid>/mem, open for write)
    memhack.py <exe> --getpos <file>
    memhack.py <exe> --setpos <file> <metres>

The pattern and the replacement are hex text of the same length, without
spaces; `??` in the pattern is any byte, `??` in the replacement keeps the
byte. The script finds the pattern in <exe> (the file, mapped as the
loader maps it) and changes the memory of the game at that address. The pattern must occur one time.
--getpos writes the place of the soldier of the player (OBJECT+0x08: the
position, 16.16 fixed point, and the yaw, 2^32 a turn) into <file>.
--setpos puts the soldier of the player <metres> in front of the place of
<file> (along its yaw), and turns it to face that place: in a multiplayer
test, the two players then see each other (build/run-mp.sh: the file is
in the shared directory). The player is g_PlayerState.player (0x96c290 in
retail), the operand of `mov eax, [...]` before the test of the dead
player in ServerCheckGameOver (0x4a2bb9), in each build.
Only an ancestor of the game can open its memory (Yama ptrace_scope 1):
run.sh opens fd 3, and this script inherits it.
"""
import math
import os
import re
import struct
import sys

def loadimage(exe):
    """The exe file as the loader maps it, at its image base (the exes have
    no relocations). The code does not change at run time, thus the file
    gives the addresses, and the script reads few bytes of the game: a read
    of all the image through /proc/<pid>/mem stops the game for seconds
    (in a multiplayer game the other side then shows "Connection
    Interrupted" and loses the server)."""
    d = open(exe, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    base, size = struct.unpack_from('<I', d, pe + 0x34)[0], struct.unpack_from('<I', d, pe + 0x50)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
    img = bytearray(size)
    for i in range(nsec):
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 40 * i + 8)
        n = min(vs or rs, rs)
        img[va:va + n] = d[rp:rp + n]
    return base, bytes(img)


def find(img, pat):
    rx = b''.join(b'.' if pat[i:i + 2] == '??' else re.escape(bytes.fromhex(pat[i:i + 2]))
                  for i in range(0, len(pat), 2))
    hits = [m.start() for m in re.finditer(rx, img, re.S)]
    if len(hits) != 1:
        sys.exit('memhack.py: the pattern occurs %d times' % len(hits))
    return hits[0]


def player(base, img):
    at = find(img, 'a1????????f64020040f84')
    ps = struct.unpack_from('<I', img, at + 1)[0]
    obj = struct.unpack('<I', os.pread(3, 4, ps))[0]
    if not obj:
        sys.exit('memhack.py: no player')
    return obj


exe = sys.argv[1]
if sys.argv[2] != '--chan':
    base, img = loadimage(exe)
if sys.argv[2] == '--getpos':
    obj = player(base, img)
    x, y, z, yaw = struct.unpack('<iiii', os.pread(3, 16, obj + 8))
    open(sys.argv[3], 'w').write('%d %d %d %d\n' % (x, y, z, yaw))
    print('memhack.py: the player at %d %d %d, yaw %d' % (x, y, z, yaw))
    sys.exit(0)
if sys.argv[2] == '--setpos':
    obj = player(base, img)
    x, y, z, yaw = (int(v) for v in open(sys.argv[3]).read().split())
    dist = float(sys.argv[4]) * 65536
    a = yaw / 2.0 ** 32 * 2 * math.pi
    nx, ny = x + int(dist * math.cos(a)), y + int(dist * math.sin(a))
    nyaw = (yaw + 2 ** 31) & 0xffffffff
    if nyaw >= 2 ** 31:
        nyaw -= 2 ** 32
    os.pwrite(3, struct.pack('<iiiiii', nx, ny, z, nyaw, 0, 0), obj + 8)
    print('memhack.py: the player put at %d %d %d, yaw %d' % (nx, ny, z, nyaw))
    sys.exit(0)
if sys.argv[2] == '--chan':
    # the sounds of the 24 channels of the assembly mixer: the table of
    # the current sounds (0x60ae40 in retail) and the volume bytes
    # (0x60c298), the pitch (0x60aea0, 16.16) and the pan (0x60c280); for each sound that is not the silent one, its count of
    # samples and its step (the AUD1 header)
    tab = int(sys.argv[3], 16)
    ptrs = struct.unpack('<24I', os.pread(3, 96, tab))
    vols = os.pread(3, 24, tab + 0x60c298 - 0x60ae40)
    pans = os.pread(3, 24, tab + 0x60c280 - 0x60ae40)
    pitch = struct.unpack('<24I', os.pread(3, 96, tab + 0x60aea0 - 0x60ae40))
    silent = tab + 0x60c2f0 - 0x60ae40
    out = []
    for i, p in enumerate(ptrs):
        if p and p != silent:
            try:
                n, step = struct.unpack('<II', os.pread(3, 8, p + 4))
            except OSError:
                n = step = 0
            out.append('%d:%d/%x/v%d/p%x/a%d' % (i, n, step, vols[i], pitch[i], pans[i]))
    print('chan', ' '.join(out))
    sys.exit(0)
pat, rep = sys.argv[2:4]
if len(pat) != len(rep) or len(pat) % 2:
    sys.exit('memhack.py: the pattern and the replacement must have the same even length')
at = find(img, pat)
for i in range(0, len(rep), 2):
    if rep[i:i + 2] != '??':
        os.pwrite(3, bytes.fromhex(rep[i:i + 2]), base + at + i // 2)
print('memhack.py: patched 0x%x' % (base + at))
