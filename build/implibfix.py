#!/usr/bin/env python3
"""Make the decorated imports of an import library import by their full
name, as the retail game does.

  build/implibfix.py <x.lib>

lib.exe gives a decorated name (`_BinkClose@4`) the name type
IMPORT_NAME_NOPREFIX: the image then imports `BinkClose@4`. Retail's
dfbhd.exe imports `_BinkClose@4` from binkw32.dll, the name as the DLL
exports it. This sets the name type of each short import object whose
symbol is `_name@n` to IMPORT_NAME (the symbol is the import name).
"""
import re
import struct
import sys


def main():
    p = sys.argv[1]
    d = bytearray(open(p, 'rb').read())
    n = 0
    i = d.find(b'\x00\x00\xff\xff')
    while i >= 0:
        ver, mach, ts, size, ordh, typ = struct.unpack_from('<HHIIHH', d, i + 4)
        if ver == 0 and mach == 0x14c:
            sym = bytes(d[i + 20:i + 20 + size]).split(b'\0')[0].decode('latin-1')
            if re.fullmatch(r'_\w+@\d+', sym) and (typ >> 2) & 7 != 1:
                struct.pack_into('<H', d, i + 18, (typ & ~(7 << 2)) | (1 << 2))
                n += 1
        i = d.find(b'\x00\x00\xff\xff', i + 1)
    open(p, 'wb').write(d)
    print(f'{p}: {n} import(s) by their full name')


if __name__ == '__main__':
    main()
