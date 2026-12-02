#!/usr/bin/env python3
"""Check the objects of the game for names that the link cannot take.

  build/dupcheck.py <obj>...

1. DUPLICATES (an error): an external symbol that two objects define,
   outside COMDAT sections. Inline functions, templates and the other
   COMDATs may be defined in many objects; a plain definition only once.
   The link keeps one of them (LNK2005, LNK4006), so the game calls the
   wrong function. Two functions with one name are found this way, which
   the call check does not see (each object calls its own).
2. GLOBALS WITH TWO TYPES OR LINKAGES (a note): a global `g_x` that one
   object references under one decorated name (a C++ type, or C linkage)
   and another defines under another (`?g_x@@3HA` against
   `?g_x@@3MA`, or `_g_x`). The objects agree on the bytes, but the link
   takes them for two variables.

Exit status 1 when there is a duplicate.
"""
import collections
import os
import re
import struct
import sys

COMDAT = 0x1000


def symbols(path):
    """[(name, defined, comdat)] of the external symbols of a COFF object."""
    d = open(path, "rb").read()
    nsec = struct.unpack_from("<H", d, 2)[0]
    symoff, nsym = struct.unpack_from("<II", d, 8)
    opt = struct.unpack_from("<H", d, 16)[0]
    chars = [struct.unpack_from("<I", d, 20 + opt + 40 * i + 36)[0] for i in range(nsec)]
    strtab = symoff + nsym * 18
    out = []
    i = 0
    while i < nsym:
        e = d[symoff + i * 18:symoff + i * 18 + 18]
        val, sec, typ, cls, naux = struct.unpack_from("<IhHBB", e, 8)
        if cls == 2:        # IMAGE_SYM_CLASS_EXTERNAL
            if e[:4] == b"\0\0\0\0":
                o = strtab + struct.unpack_from("<I", e, 4)[0]
                name = d[o:d.index(b"\0", o)].decode("latin-1")
            else:
                name = e[:8].rstrip(b"\0").decode("latin-1")
            if sec > 0:
                out.append((name, True, bool(chars[sec - 1] & COMDAT)))
            elif sec == 0 and val == 0:
                out.append((name, False, False))
            # sec == 0 and val > 0: a common symbol, merged by the link
        i += 1 + naux
    return out


def gname(sym):
    m = re.match(r"^\?(g_\w+)@@[0-9]", sym) or re.match(r"^_(g_\w+)$", sym)
    return m.group(1) if m else None


def main():
    objs = sys.argv[1:]
    plain = collections.defaultdict(set)    # symbol -> objects that define it (not COMDAT)
    defined = set()
    refs = collections.defaultdict(set)
    for o in objs:
        for name, is_def, comdat in symbols(o):
            if is_def:
                defined.add(name)
                if not comdat:
                    plain[name].add(os.path.basename(o))
            else:
                refs[name].add(os.path.basename(o))
    dups = {s: sorted(o) for s, o in plain.items() if len(o) > 1}
    for s in sorted(dups):
        print(f"DUPLICATE  {s}: defined in {', '.join(dups[s])}")
    by_g = collections.defaultdict(set)
    for s in defined:
        g = gname(s)
        if g:
            by_g[g].add(s)
    mism = []
    for s, users in refs.items():
        g = gname(s)
        if g and s not in defined and by_g.get(g):
            mism.append((s, sorted(by_g[g]), sorted(users)))
    for s, defs, users in sorted(mism):
        print(f"TWO TYPES  {s} (in {', '.join(users[:3])}{'...' if len(users) > 3 else ''}) "
              f"is defined as {', '.join(defs)}")
    print(f"dupcheck: {len(dups)} duplicate(s), {len(mism)} global(s) with two types or linkages")
    return 1 if dups else 0


if __name__ == "__main__":
    sys.exit(main())
