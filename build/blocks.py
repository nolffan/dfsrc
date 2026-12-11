#!/usr/bin/env python3
"""The blocks of globals of the modern build (docs/MODERN.md).

    build/blocks.py <dfbhd.exe> [--list]

In retail some groups of globals are one object: a function clears the
block, or copies into it, from its first address. In our source each
member is a separate global, and the link puts them in other places. The
modern build calls DfsrcClearBlock / DfsrcCopyBlock (src/dfbhd/blocks.c)
in place of the memset or the copy. These work from the table
g_DfsrcBlocks, which this script writes into the linked exe: for each
block, each of our globals whose retail address is in the block, with our
address and its size.

The retail address of a global comes from the comment of its definition
(`int g_Name;  // 0xADDR`). A global without one is not in the table:
--list shows the members that the script finds. The size is the distance to the next symbol in
our map, and not more than the distance to the next known retail address
or the end of the block.

--list writes the table to stdout and does not change the exe.
"""
import glob, os, re, struct, sys

# (retail address, size, the function that clears or copies the block)
BLOCKS = [
    (0x71f4b8, 0xa7d94, 'InitClient'),
    (0x714410, 0x1000, 'ClearItems'),
    (0x9f52a0, 0x18, 'StartMission'),
    (0x9f20b4, 0x28, 'ApplyGameOptions'),
    (0xb7fe60, 0x8b8, 'InitGSys'),
    (0x9f3660, 0x28, 'the colours of the texts, a table (StartMission, overlay.cpp)'),
]
MAGIC = 0x4b4c4244          # 'DBLK'
TABLE = 'g_DfsrcBlocks'
TABLE_WORDS = 0x4000

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)


def main():
    exe = sys.argv[1]
    listonly = '--list' in sys.argv
    mapf = exe[:-4] + '.map'
    syms = []
    for line in open(mapf, errors='replace'):
        m = re.match(r'\s*000[0-9]:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s', line)
        if m:
            syms.append((int(m.group(2), 16), m.group(1)))
    syms.sort()
    addr = {n: a for a, n in syms}
    size = {}
    for i, (a, n) in enumerate(syms):
        size[n] = (syms[i + 1][0] - a) if i + 1 < len(syms) else 4
    # the retail address: the comments of the definitions
    comment = {}
    for f in glob.glob(os.path.join(root, 'src/dfbhd/*.c*')):
        for line in open(f, errors='replace'):
            m = re.match(r'(?!\s*extern)(?!\s*#)[^/(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=[^;]*)?;\s*//\s*0x([0-9a-f]{6})\b', line)
            if m:
                comment.setdefault(m.group(1), int(m.group(2), 16))
    where = {}
    for a, n in syms:
        m = re.match(r'\??_?(\w+?)(?:@@.*)?$', n)
        if m and m.group(1) in comment:
            where[n] = comment[m.group(1)]
    starts = sorted(set(where.values()))
    nxt = {a: b for a, b in zip(starts, starts[1:] + [starts[-1] + 4])}
    words = []
    for lo, n, fn in BLOCKS:
        ents = []
        for name, ra in where.items():
            if lo <= ra < lo + n and addr[name] < 0x10000000:
                sz = min(size[name], nxt[ra] - ra, lo + n - ra)
                ents.append((ra, addr[name], sz, name))
        ents.sort()
        if listonly:
            print('block 0x%x, 0x%x bytes (%s): %d globals' % (lo, n, fn, len(ents)))
            for ra, oa, sz, name in ents:
                print('  0x%06x -> 0x%06x 0x%x %s' % (ra, oa, sz, name))
        words += [lo, n, len(ents)]
        for ra, oa, sz, name in ents:
            words += [ra, oa, sz]
    words += [0]
    if listonly:
        return
    if len(words) + 1 > TABLE_WORDS:
        sys.exit('blocks.py: the table needs %d words, it has %d' % (len(words) + 1, TABLE_WORDS))
    # the file offset of the table
    tsym = [a for a, n in syms if n in ('_' + TABLE, '?' + TABLE)]
    if not tsym:
        sys.exit('blocks.py: no %s in %s' % (TABLE, mapf))
    ta = tsym[0]
    d = bytearray(open(exe, 'rb').read())
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
    for i in range(nsec):
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 40 * i + 8)
        if 0x400000 + va <= ta < 0x400000 + va + rs:
            fo = rp + ta - 0x400000 - va
            break
    else:
        sys.exit('blocks.py: %s is not in the file (in .bss?)' % TABLE)
    if struct.unpack_from('<I', d, fo)[0] != MAGIC:
        sys.exit('blocks.py: %s does not start with the magic' % TABLE)
    struct.pack_into('<%dI' % len(words), d, fo + 4, *words)
    open(exe, 'wb').write(d)
    print('blocks.py: %d blocks, %d words in %s' % (len(BLOCKS), len(words), TABLE))


main()
