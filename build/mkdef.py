#!/usr/bin/env python3
"""Write a module-definition file (.def) of a DLL's exports, from which
lib.exe makes an import library (`lib /DEF:x.def /OUT:x.lib`).

  build/mkdef.py <dll> <out.def>

The game imports from three DLLs whose import libraries are in no SDK that
we hold: binkw32.dll (RAD's Bink), APIClient.dll (Ideazon's Zboard client)
and IBrowse.dll (the game's in-game browser). build/link.sh makes their
import libraries from the installed retail DLLs.

The names are written as the DLL exports them, without ordinals: the game
imports by name. A name with an @n suffix (stdcall, `_BinkOpen@8`) is
written `BinkOpen@8=_BinkOpen@8` (lib.exe adds the underscore of the
symbol back); build/implibfix.py then makes the import name the full
`_BinkOpen@8`, as retail imports it.
"""
import os
import struct
import sys


def exports(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = pe + 24
    optsz = struct.unpack_from("<H", d, pe + 20)[0]
    exp_rva = struct.unpack_from("<I", d, opt + 96)[0]
    secs = []
    for i in range(nsec):
        o = opt + optsz + 40 * i
        va, vsz, raw = struct.unpack_from("<I", d, o + 12)[0], struct.unpack_from("<I", d, o + 8)[0], \
            struct.unpack_from("<I", d, o + 20)[0]
        secs.append((va, max(vsz, struct.unpack_from("<I", d, o + 16)[0]), raw))

    def off(rva):
        for va, sz, raw in secs:
            if va <= rva < va + sz:
                return raw + rva - va
        raise ValueError(f"rva {rva:#x} in no section")

    if not exp_rva:
        return os.path.basename(path), []
    e = off(exp_rva)
    name_rva, base, nfun, nnames, afun, anames, aords = struct.unpack_from("<IIIIIII", d, e + 12)
    dll = d[off(name_rva):d.index(b"\0", off(name_rva))].decode("latin-1")
    out = []
    for i in range(nnames):
        n_rva = struct.unpack_from("<I", d, off(anames) + 4 * i)[0]
        ordinal = struct.unpack_from("<H", d, off(aords) + 2 * i)[0] + base
        name = d[off(n_rva):d.index(b"\0", off(n_rva))].decode("latin-1")
        out.append((name, ordinal))
    return dll, out


def main():
    dll, out_def = sys.argv[1], sys.argv[2]
    name, ex = exports(dll)
    with open(out_def, "w", newline="\r\n") as f:
        f.write(f"LIBRARY {name}\nEXPORTS\n")
        for n, o in sorted(ex, key=lambda x: x[1]):
            if "@" in n and n.startswith("_"):
                n = f"{n[1:]}={n}"
            f.write(f"    {n}\n")
    print(f"{out_def}: {len(ex)} exports of {name}")


if __name__ == "__main__":
    main()
