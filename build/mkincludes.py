#!/usr/bin/env python3
"""Write the /INCLUDE: options that keep in the link every function of
ours that has a retail address, also when nothing calls it yet.

  build/mkincludes.py <objdir> <srcdir> <out.rsp> [<lo> <hi>]

With <lo> and <hi> (hexadecimal), only the addresses in lo..hi-1 count:
the copies of the game's files in src/dfbhdmed/ also name addresses of
dfbhd.exe, and those functions are not in the mission editor. The
address can then also be in an earlier comment of the comment lines
directly above the definition, and a function is kept only from the
object of its own source file (a member function: of its own class).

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


def addresses(srcdir, lo=0, hi=1 << 32, deep=False):
    """{name: set(addresses)} from the definitions of the sources. deep:
    also an address at the start of an earlier comment of the comments
    directly above the definition (a note of several lines between the
    address and the definition)."""
    out = collections.defaultdict(set)
    count = collections.Counter()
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
            j = i - 1
            while deep and not a and j >= 0 and lines[j].strip() and \
                    (lines[j].lstrip().startswith(('//', '/*', '*')) or
                     lines[j].rstrip().endswith('*/') or lines[j].startswith(' ')):
                a = re.match(r'^(?://|/\*|\s\*)\s*0x([0-9a-f]{6})\b', lines[j])
                j -= 1
            name = m.group(1)
            if deep:
                # a prototype on several lines is not a definition: a `;`
                # before the `{`
                rest = '\n'.join(lines[i:i + 12])
                if rest.find(';') >= 0 and (rest.find('{') < 0 or rest.find(';') < rest.find('{')):
                    continue
                c = re.search(r'(\w+)::~?' + name + r'\s*\(', l)
                key = (os.path.splitext(os.path.basename(p))[0].lower(),
                       (c.group(1) + '::' if c else '') + name)
                count[key] += 1
            if a and lo <= int(a.group(1), 16) < hi:
                if deep:
                    # the file and the class: (stem, "Class::Name")
                    c = re.search(r'(\w+)::~?' + name + r'\s*\(', l)
                    name = (os.path.splitext(os.path.basename(p))[0].lower(),
                            (c.group(1) + '::' if c else '') + name)
                out[name].add(int(a.group(1), 16))
    if deep:
        # an overloaded function: the address does not tell which one
        for k in [k for k in out if count[k] > 1]:
            del out[k]
    return out


def qualified(sym):
    """"Class::Name" of a C++ member function symbol, the bare name of
    another function symbol."""
    m = re.match(r'\?(\w+)@(\w+)@@', sym)
    if m and not sym.startswith('??'):
        return m.group(2) + '::' + m.group(1)
    return plain(sym)


def plain(sym):
    """The bare name of a C or C++ (member) function symbol."""
    if sym.startswith('?'):
        return sym[1:].split('@')[0]
    return sym[1:] if sym.startswith('_') else sym


def main():
    objdir, srcdir, out = sys.argv[1:4]
    rng = [int(a, 16) for a in sys.argv[4:6]]
    addr = addresses(srcdir, *rng, deep=bool(rng))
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
            if rng:
                # only a function of the file of the same name in srcdir:
                # the objects of the game's files (GLib2) have the same
                # member names as the editor's copies of other files
                n = (os.path.splitext(os.path.basename(o))[0].lower(), qualified(sym))
            a = addr.get(n)
            if a and len(a) == 1 and len(by_addr[next(iter(a))]) == 1:
                keep.add(sym)
    with open(out, 'w') as f:
        for s in sorted(keep):
            f.write(f'/INCLUDE:{s}\n')
    print(f'{out}: {len(keep)} function(s) kept')


if __name__ == '__main__':
    main()
