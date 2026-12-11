#!/usr/bin/env python3
"""Compare the globals of two memory dumps of the running game.

    build/memdiff.py <retail mem.bin> <our mem.bin> [<our dfbhd.map>]
    build/memdiff.py --static [<our dfbhd.map>]

--static compares the initial values in the files (out/reference/dfbhd.exe
and our link): it finds a global with an initialiser in retail that our
source does not give, without a run.

The dumps are those of `RUN_DUMP=1 build/run.sh retail|ours` (the loaded
image from 0x400000). Each global of our link is put at its retail address:
the data references of out/progress/datarefs.csv (our symbol and offset
against the retail operand, by vote) give the address. The size is the
distance to the next symbol, in our map or (of the mapped symbols) in retail. For each global whose bytes are not
the same, one line gives the symbol, the two addresses and the first
different dwords. A dword that is a pointer into the image or the heap in
both dumps does not count: the two links put things at other addresses.
"""
import collections, csv, re, struct, sys

BASE = 0x400000


def image(path):
    """The file as it is loaded at BASE (no relocations): the initial memory."""
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    size = struct.unpack_from('<I', d, pe + 0x50)[0]
    m = bytearray(size)
    o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
    for i in range(nsec):
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 40 * i + 8)
        n = min(vs or rs, rs)
        m[va:va + n] = d[rp:rp + n]
    return bytes(m)


def main():
    args = sys.argv[1:]
    if args and args[0] == '--static':
        retail = image('out/reference/dfbhd.exe')
        mapf = args[1] if len(args) > 1 else 'src/built/Release/dfbhd-link/dfbhd.map'
        ours = image(mapf[:-4] + '.exe')
    else:
        retail = open(args[0], 'rb').read()
        ours = open(args[1], 'rb').read()
        mapf = args[2] if len(args) > 2 else 'src/built/Release/dfbhd-link/dfbhd.map'
    # our symbols in the data sections: address -> name
    syms = []
    for line in open(mapf, errors='replace'):
        m = re.match(r'\s*000[34]:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s', line)
        if m:
            syms.append((int(m.group(2), 16), m.group(1)))
    syms.sort()
    addr = {n: a for a, n in syms}
    size = {}
    for i, (a, n) in enumerate(syms):
        size[n] = (syms[i + 1][0] - a) if i + 1 < len(syms) else 4
    # the retail address of each symbol, by vote of the data references
    votes = collections.defaultdict(collections.Counter)
    for x in csv.DictReader(open('out/progress/datarefs.csv')):
        if x['target'] != 'dfbhd.exe':
            continue
        m = re.match(r'(.*?)(?:\+0x([0-9a-f]+))?$', x['ours'])
        name, off = m.group(1), int(m.group(2) or '0', 16)
        try:
            ship = int(x['shipped operand'], 16)
        except ValueError:
            continue
        if name in addr:
            votes[name][ship - off] += 1
    def ptr(v):
        return 0x400000 <= v < 0x20000000 or 0x7b000000 <= v < 0x80000000
    where = {name: c.most_common(1)[0][0] for name, c in votes.items()}
    # the others: the address in the comment of the definition in the
    # source (`int g_Name;  // 0xADDR`), by the name without decoration
    import glob
    comment = {}
    for f in glob.glob('src/dfbhd/*.c') + glob.glob('src/dfbhd/*.cpp'):
        for line in open(f, errors='replace'):
            m = re.match(r'(?!\s*extern)[^/(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=[^;]*)?;\s*//\s*0x([0-9a-f]{6})\b', line)
            if m:
                comment.setdefault(m.group(1), int(m.group(2), 16))
    for a, n in syms:
        m = re.match(r'\??_?(\w+?)(?:@@.*)?$', n)
        plain = m and m.group(1)
        if n not in where and plain in comment:
            where[n] = comment[plain]
    starts = sorted(set(where.values()))
    nxt = {a: b for a, b in zip(starts, starts[1:] + [starts[-1] + 4])}
    rows = []
    for name, ra in where.items():
        oa = addr[name]
        n = min(size[name], nxt[ra] - ra, 0x100000)
        r = retail[ra - BASE:ra - BASE + n]
        o = ours[oa - BASE:oa - BASE + n]
        if len(r) != n or len(o) != n or r == o:
            continue
        diffs = []
        for i in range(0, n - 3, 4):
            a, b = struct.unpack_from('<I', r, i)[0], struct.unpack_from('<I', o, i)[0]
            if a != b and not (ptr(a) and ptr(b)):
                diffs.append((i, a, b))
        if diffs:
            rows.append((ra, name, oa, n, diffs))
    for ra, name, oa, n, diffs in sorted(rows):
        d = ' '.join('+%x:%08x/%08x' % t for t in diffs[:4])
        print('0x%06x %-40s ours 0x%06x size 0x%x, %d dwords: %s' % (ra, name[:40], oa, n, len(diffs), d))
    print('%d globals differ (retail/ours values)' % len(rows), file=sys.stderr)


main()
