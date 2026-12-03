#!/usr/bin/env python3
"""Write the /INCLUDE: options that keep in the link every function of
ours that has a retail address, also when nothing calls it yet.

  build/mkincludes.py <objdir> <srcdir> <out.rsp>

The link drops a function that nothing references (/OPT:REF): a function
whose callers are not written yet is then not in the image, and the
scorer counts its address as unwritten. /OPT:NOREF keeps everything, also
the functions that two files define under two names (one retail address),
which the scorer cannot place. This keeps only the functions whose
address comment (`// 0xADDR` or `/* 0xADDR */` on the line of the definition or in the
comment lines directly above it) names an address that no other
definition names.
"""
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dupcheck import symbols  # noqa: E402

DEF = re.compile(r'^(?:extern "C" )?(?:static\s+)?[A-Za-z_][\w \*:<>,~]*?[\s\*:~](\w+)\s*\([^;]*$')


def addresses(srcdir):
    """{name: set(addresses)} from the definitions of the sources."""
    out = collections.defaultdict(set)
    for p in sorted(glob.glob(os.path.join(srcdir, '*.c')) + glob.glob(os.path.join(srcdir, '*.cpp'))):
        lines = open(p, encoding='latin-1').read().split('\n')
        for i, l in enumerate(lines):
            if l.startswith(('//', '#', ' ', '\t')) or l.rstrip().endswith(';') or l.startswith('extern "C" {'):
                continue
            m = DEF.match(l)
            if not m:
                continue
            a = re.search(r'(?://|/\*)\s*0x([0-9a-f]{6})\b', l)
            j = i - 1
            while not a and j >= 0 and lines[j].startswith(('//', '/*', ' *')):
                a = re.match(r'^(?://|/\*|\s\*)\s*0x([0-9a-f]{6})\b', lines[j])
                j -= 1
            if a:
                out[m.group(1)].add(int(a.group(1), 16))
    return out


def plain(sym):
    """The bare name of a C or C++ (member) function symbol."""
    if sym.startswith('?'):
        return sym[1:].split('@')[0]
    return sym[1:] if sym.startswith('_') else sym


def main():
    objdir, srcdir, out = sys.argv[1:4]
    addr = addresses(srcdir)
    by_addr = collections.defaultdict(set)
    for n, s in addr.items():
        for a in s:
            by_addr[a].add(n)
    keep = set()
    for o in sorted(glob.glob(os.path.join(objdir, '*.obj'))):
        for sym, is_def, _comdat in symbols(o):
            if not is_def or sym.startswith('??_') or '@@3' in sym or '@@2' in sym:
                continue
            n = plain(sym)
            a = addr.get(n)
            if a and len(a) == 1 and len(by_addr[next(iter(a))]) == 1:
                keep.add(sym)
    with open(out, 'w') as f:
        for s in sorted(keep):
            f.write(f'/INCLUDE:{s}\n')
    print(f'{out}: {len(keep)} function(s) kept')


if __name__ == '__main__':
    main()
