#!/usr/bin/env python3
"""Write a COFF object that defines every symbol that the link of the game
cannot resolve yet: the functions that are not written, and the globals
that no source defines.

  build/mkstubs.py [--layout] <unresolved.txt> <out.obj> [<silent.txt>]

<unresolved.txt> has one symbol a line (the names that the first pass of
build/link.sh reports as unresolved). Each FUNCTION gets 16 bytes of int3
in .text (a call of a function that is not written stops at a breakpoint).
Each DATA symbol gets 0x1000 bytes in .bss. A symbol is data when it is a
C name that starts with g_, or a C++ name whose storage class (the first
character after its first "@@") is a digit (global or static member data,
vtables).

A function listed in build/stubs-silent.txt (one symbol a line, then a
tab and the reason) gets `xor eax,eax; ret` instead: code that is not C
source at all (the hand-written assembly of the sound mixer), so that the
game can run without it. Every other function stub stops the game.

The stubs are made again at each link: when a function is written, its
stub goes away. They are not part of the retail game.

With --layout (the mission editor, build/medlink.sh), each data symbol
that is named for its retail address (g_<hex>) is at the same distance
from the first one as in the retail image: one block of .bss holds them
all. Then two names of one retail object (an object and a field of it,
which two files named in two ways) are one place in our image too, as
the code expects. The other data symbols follow the block.
"""
import re
import struct
import sys

FUNC_SIZE = 16
DATA_SIZE = 0x1000


def is_data(sym):
    if sym.startswith("?"):
        k = sym.find("@@")
        return k > 0 and k + 2 < len(sym) and sym[k + 2].isdigit()
    return sym.startswith("_g_")


SILENT = b"\x33\xc0\xc3" + b"\xcc" * (FUNC_SIZE - 3)     # xor eax,eax; ret


def silent_list(path):
    try:
        return {l.split("\t")[0].strip() for l in open(path)
                if l.strip() and not l.startswith("#")}
    except FileNotFoundError:
        return set()


def data_offsets(data, layout):
    """{symbol: offset in .bss}, and the size of .bss."""
    off, end = {}, 0
    if layout:
        addr = {s: int(s[3:], 16) for s in data if re.match(r"_g_[0-9a-f]+$", s)}
        if addr:
            base = min(addr.values())
            for s, a in addr.items():
                off[s] = a - base
            end = max(off.values()) + DATA_SIZE
    for s in data:
        if s not in off:
            off[s] = end
            end += DATA_SIZE
    return off, end


def write(syms, out, silent=frozenset(), layout=False):
    funcs = [s for s in syms if not is_data(s)]
    data = [s for s in syms if is_data(s)]
    text = b"".join(SILENT if s in silent else b"\xcc" * FUNC_SIZE for s in funcs)
    doff, bss = data_offsets(data, layout)
    nsec = 2
    hdr_size = 20 + 40 * nsec
    text_ptr = hdr_size
    sym_ptr = text_ptr + len(text)
    strtab = bytearray(4)
    symtab = bytearray()

    def name_field(n):
        b = n.encode("latin-1")
        if len(b) <= 8:
            return b.ljust(8, b"\0")
        off = len(strtab)
        strtab.extend(b + b"\0")
        return struct.pack("<II", 0, off)

    for i, s in enumerate(funcs):
        symtab += name_field(s) + struct.pack("<IhHBB", i * FUNC_SIZE, 1, 0x20, 2, 0)
    for s in data:
        symtab += name_field(s) + struct.pack("<IhHBB", doff[s], 2, 0, 2, 0)
    struct.pack_into("<I", strtab, 0, len(strtab))
    nsyms = len(funcs) + len(data)
    f = bytearray()
    f += struct.pack("<HHIIIHH", 0x14C, nsec, 0, sym_ptr, nsyms, 0, 0)
    # .text: code, execute, read, align 16
    f += b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(text), text_ptr if text else 0, 0, 0, 0, 0, 0x60500020)
    # .bss: uninitialized data, read, write, align 4
    f += b".bss\0\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, bss, 0, 0, 0, 0, 0, 0xC0300080)
    f += text + symtab + strtab
    open(out, "wb").write(bytes(f))
    return len(funcs), len(data)


def main():
    layout = "--layout" in sys.argv
    args = [a for a in sys.argv if a != "--layout"]
    syms = sorted({l.strip() for l in open(args[1]) if l.strip()})
    silent = silent_list(args[3]) if len(args) > 3 else set()
    nf, nd = write(syms, args[2], silent, layout)
    ns = len([s for s in syms if s in silent])
    print(f"{args[2]}: {nf} function stub(s) ({ns} silent), {nd} data stub(s)")


if __name__ == "__main__":
    main()
