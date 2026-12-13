#!/usr/bin/env python3
"""Give the dialogs of a .res file the menus that llvm-rc cannot compile.

  build/clang/resmenu.py <x.res> <NAME>=<menu id> [...]

llvm-rc (LLVM 18) has no MENU statement in a DIALOG, which dfbhd.rc uses
once (CINE_EDITOR: MENU 114). link.sh compiles a copy of the script
without the statement; this writes the menu into the dialog's template:
the menu field after the 18 bytes of the DLGTEMPLATE header is 0x0000
(none), and becomes 0xFFFF and the ordinal of the menu.
"""
import struct
import sys


def name_at(d, i):
    """The name or ordinal at i of a resource header, and the offset after it."""
    if d[i:i + 2] == b'\xff\xff':
        return struct.unpack_from('<H', d, i + 2)[0], i + 4
    j = i
    while d[j:j + 2] != b'\0\0':
        j += 2
    return d[i:j].decode('utf-16-le'), j + 2


def main():
    path = sys.argv[1]
    want = {k.upper(): int(v) for k, v in (a.split('=') for a in sys.argv[2:])}
    d = open(path, 'rb').read()
    out = bytearray()
    i = 0
    done = set()
    while i < len(d):
        size, hsize = struct.unpack_from('<II', d, i)
        head = bytearray(d[i:i + hsize])
        data = bytearray(d[i + hsize:i + hsize + size])
        typ, j = name_at(d, i + 8)
        name, j = name_at(d, j)
        if typ == 5 and isinstance(name, str) and name.upper() in want:
            if data[18:20] != b'\0\0':
                sys.exit(f'resmenu.py: {name} already has a menu')
            # the end of the template's header: the menu, the class, the
            # title, and with DS_SETFONT the point size and the font name;
            # the items start at the next multiple of 4
            style = struct.unpack_from('<I', data, 0)[0]
            def skip(k):  # a name or an ordinal
                if data[k:k + 2] == b'\xff\xff':
                    return k + 4
                while data[k:k + 2] != b'\0\0':
                    k += 2
                return k + 2
            k = skip(skip(skip(18)))  # the menu, the class, the title
            if style & 0x40:  # DS_SETFONT
                k = skip(k + 2)
            items = data[(k + 3) & ~3:]
            hdr = data[:18] + struct.pack('<HH', 0xFFFF, want[name.upper()]) + data[20:k]
            data = hdr + b'\0' * (-len(hdr) % 4) + items
            struct.pack_into('<I', head, 0, len(data))
            done.add(name.upper())
        out += head + data
        out += b'\0' * (-len(out) % 4)
        i += hsize + size
        i += -i % 4
    missing = set(want) - done
    if missing:
        sys.exit(f'resmenu.py: no dialog {", ".join(sorted(missing))} in {path}')
    open(path, 'wb').write(out)


if __name__ == '__main__':
    main()
