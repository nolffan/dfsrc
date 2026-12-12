#!/usr/bin/env python3
"""The count of pixels that are different in two pictures of the same size.

    same.py a.png b.png [a2.png b2.png ...]
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from png import load

args = sys.argv[1:]
for i in range(0, len(args), 2):
    a, b = load(args[i]), load(args[i + 1])
    if a[:2] != b[:2]:
        print('%s %s: other sizes' % (args[i], args[i + 1]))
        continue
    w, h, bpp, ra = a
    rb = b[3]
    n = 0
    for y in range(h):
        if ra[y] != rb[y]:
            r1, r2 = ra[y], rb[y]
            n += sum(1 for x in range(w) if r1[x * bpp:x * bpp + 3] != r2[x * b[2]:x * b[2] + 3])
    print('%s: %d pixels differ' % (args[i + 1], n))
