#!/usr/bin/env python3
"""Read memory from a dump of build/run.sh (RUN_DUMP=1): out/run/heap.bin
(the writable mappings) and out/run/mem.bin (the image at 0x400000).

    from heapread import Mem; m = Mem('out/run'); m.u32(0x715908)
"""
import bisect, os, struct


class Mem:
    def __init__(self, run):
        self.regions = []
        d = open(os.path.join(run, 'heap.bin'), 'rb').read()
        o = 0
        while o < len(d):
            lo, n = struct.unpack_from('<II', d, o)
            self.regions.append((lo, d[o + 8:o + 8 + n]))
            o += 8 + n
        img = os.path.join(run, 'mem.bin')
        if os.path.exists(img):
            self.regions.append((0x400000, open(img, 'rb').read()))
        self.regions.sort(key=lambda r: r[0])
        self.starts = [r[0] for r in self.regions]

    def read(self, a, n):
        i = bisect.bisect_right(self.starts, a) - 1
        if i < 0:
            raise KeyError(hex(a))
        lo, d = self.regions[i]
        if a + n > lo + len(d):
            raise KeyError(hex(a))
        return d[a - lo:a - lo + n]

    def u32(self, a):
        return struct.unpack('<I', self.read(a, 4))[0]

    def i32(self, a):
        return struct.unpack('<i', self.read(a, 4))[0]
