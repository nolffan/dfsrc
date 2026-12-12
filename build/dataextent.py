#!/usr/bin/env python3
"""dataextent.py -- find the globals of our source that are smaller than the
object that the retail code uses, or that are two names for one retail
object.

The score masks the relocated operands. Thus a function that reads
`g_Tab[7]` is byte-identical when our g_Tab has 5 entries: in our link the
read goes into the next global. This script reads each DIR32 operand of
each identical function two times: in our linked image and in the retail
image, at the same offset. Our operand gives our symbol (the symbol of the
relocation in our object) and the offset into it; the retail operand gives
the retail address. Then it reports:

  PAST    a read or a write at a constant offset at or after the end of
          our symbol (its size is the distance to the next symbol of our
          map). In retail the access is inside the object; in our link it
          reads or writes the next global.
  BEFORE  a constant access before the start of our symbol (not an address
          that the compiler folded, `t[i - 1]`: that has an index register).
  MERGED  one retail address that two or more of our symbols reach. In
          retail it is one object (or one field); our source declares two.
  SPLIT   one symbol of ours that reaches two or more retail objects (the
          retail address minus our offset is not the same at each access).
          In retail they are two globals; our source gives them one name,
          thus a function reads the value of the other global.
  SPAN    an access with an index register, or an address that the code
          takes, of a symbol that is smaller in our link than the space to
          the next symbol of ours in retail. This is only a sign: the code
          can index past our end. Only with --span. --src gives the
          source directories: the `// 0xADDR` comments of the definitions
          there give the retail addresses of more globals (a closer next
          global in retail).
  END     an address after the end of our symbol that the code takes but
          does not read: usually the end of a loop over a field of an
          array (`&t[n].field`). Only with --span.

Each line gives the symbol, our size, the retail address, the offsets and
one function that does the access.

usage: dataextent.py --image=<retail exe> --ours=<our exe> --map=<our map>
          --pairs=<pairs.csv> --label=<target> --objs=<dir>
          [--known=<file>] [--span [--src=<dir>,...]] [--check] [--sites=<text>]

--sites=<text> lists each access of the symbols whose names hold the text.

--known names a file of lines `KIND symbol [symbol...]  # reason`: the
cases that are known and correct. With --check the exit status is 1 when a
PAST, BEFORE, MERGED or SPLIT line is not in that file.

The pairs (our function at a retail address) are those of the scorer
(pairs.csv). Where it pairs two functions with the same bytes the wrong
way, a MERGED line can be false: list it with the reason.
"""
import bisect
import collections
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
try:
    import x86len  # noqa: E402
except ImportError:  # from build/, the tools are in ext/tools
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                    "..", "ext", "tools"))
    import x86len  # noqa: E402

DIR32 = 0x06


class Image:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        d = self.d
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec = struct.unpack_from("<H", d, pe + 6)[0]
        optsz = struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        self.secs = []
        for i in range(nsec):
            s = pe + 24 + optsz + i * 40
            name = d[s:s + 8].rstrip(b"\0").decode("latin-1")
            vs, va, rs, rp = struct.unpack_from("<IIII", d, s + 8)
            self.secs.append((name, self.base + va, vs, rs, rp))

    def bytes(self, va, n):
        for _nm, sva, vs, rs, rp in self.secs:
            if sva <= va and va + n <= sva + min(vs, rs):
                o = rp + va - sva
                return self.d[o:o + n]
        return None

    def dword(self, va):
        b = self.bytes(va, 4)
        return struct.unpack("<I", b)[0] if b else None

    def data(self, va):
        """va is in a section that is not code."""
        return any(sva <= va < sva + vs for nm, sva, vs, _r, _p in self.secs
                   if nm not in (".text", "_text", ".text$x"))


def coff(path):
    """{function: (section data, start, end, [(offset, symbol, external)])}
    of one object: the DIR32 relocations of each function."""
    data = open(path, "rb").read()
    machine, nsec, _ts, symoff, nsyms, optsz, _ch = struct.unpack_from("<HHIIIHH", data, 0)
    if machine != 0x14C:
        return {}
    strtab = data[symoff + nsyms * 18:]

    def symname(raw):
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            return strtab[off:strtab.find(b"\0", off)].decode("latin-1")
        return raw.rstrip(b"\0").decode("latin-1")

    entries = [None] * nsyms
    i = 0
    while i < nsyms:
        raw = data[symoff + i * 18:symoff + i * 18 + 18]
        value, secnum, typ, storage, naux = struct.unpack_from("<IhHBB", raw, 8)
        entries[i] = (symname(raw[:8]), value, secnum, typ, storage)
        i += 1 + naux
    out = {}
    for si in range(1, nsec + 1):
        s = 20 + optsz + (si - 1) * 40
        _vs, _va, rawsz, rawp, relp, _lnp, nrel, _nln = struct.unpack_from("<IIIIIIHH", data, s + 8)
        flags = struct.unpack_from("<I", data, s + 36)[0]
        if not flags & 0x20 or rawsz == 0 or rawp == 0:
            continue
        code = data[rawp:rawp + rawsz]
        rels = []
        for r in range(nrel):
            va, idx, typ = struct.unpack_from("<IIH", data, relp + r * 10)
            if typ != DIR32 or idx >= nsyms or entries[idx] is None:
                continue
            name, _v, sn, _t, st = entries[idx]
            rels.append((va, name, st == 2))
        fsyms = sorted((e[1], e[0]) for e in entries
                       if e and e[2] == si and e[4] in (2, 3) and e[3] == 0x20)
        for j, (v, n) in enumerate(fsyms):
            end = fsyms[j + 1][0] if j + 1 < len(fsyms) else rawsz
            out[n] = (code, v, end, [(o - v, sy, ext) for o, sy, ext in rels
                                     if v <= o < end])
    return out


def read_map(path):
    """[(address, name, object)] of the map, publics and statics."""
    syms = []
    for line in open(path, errors="replace"):
        m = re.match(r"\s*000[1-9]:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+(?:[fi]\s+)*(\S+)?", line)
        if m:
            syms.append((int(m.group(2), 16), m.group(1), m.group(3) or ""))
    syms.sort()
    return syms


def insn_at(code, start, end, off):
    """The instruction of the function code[start:end] that holds the
    field at start+off, or None."""
    for ins in x86len.walk(code, start, end):
        if ins.off <= start + off < ins.off + ins.length:
            return ins
        if ins.off > start + off:
            break
    return None


def opts():
    o = {"--span": False, "--check": False}
    for a in sys.argv[1:]:
        k, eq, v = a.partition("=")
        o[k] = v if eq else True
    for k in ("--image", "--ours", "--map", "--pairs", "--label", "--objs"):
        if k not in o:
            sys.exit(__doc__)
    return o


def main():
    o = opts()
    retail, ours = Image(o["--image"]), Image(o["--ours"])
    syms = read_map(o["--map"])
    saddr = [a for a, _n, _o in syms]
    data_syms = [(a, n) for a, n, _o in syms if ours.data(a)]
    daddr = [a for a, _n in data_syms]
    addr_of = {}
    func_at = {}
    for a, n, ob in syms:
        addr_of.setdefault(n, a)
        func_at.setdefault((ob.lower(), n), a)

    def size_of(a):
        j = bisect.bisect_right(daddr, a)
        return (daddr[j] - a) if j < len(daddr) else 4

    def sym_of(va):
        j = bisect.bisect_right(daddr, va) - 1
        return data_syms[j] if j >= 0 else (va, "?")

    objs = {}
    # (symbol) -> [(offset, retail address, kind, where)]
    acc = collections.defaultdict(list)
    for r in csv.DictReader(open(o["--pairs"])):
        if r["target"] != o["--label"] or r["status"] != "identical":
            continue
        obj, _, fn = r["symbol"].partition(":")
        if obj not in objs:
            p = os.path.join(o["--objs"], obj)
            objs[obj] = coff(p) if os.path.exists(p) else {}
        f = objs[obj].get(fn)
        fa = func_at.get((obj.lower(), fn))
        if not f or fa is None:
            continue
        code, start, end, rels = f
        sa = int(r["shipped"], 16)
        for off, sym, ext in rels:
            ov, sv = ours.dword(fa + off), retail.dword(sa + off)
            if ov is None or sv is None or not ours.data(ov):
                continue
            if ext and sym in addr_of and ours.data(addr_of[sym]):
                base = addr_of[sym]
            elif ext:
                base, sym = sym_of(ov)
            else:
                # a static: the map does not give its address or size
                continue
            ins = insn_at(code, start, end, off)
            if ins is None:
                kind = "?"
            elif ins.disp_off == start + off:
                if ins.mod == 0 and ins.rm == 5 or ins.op in (0xA0, 0xA1, 0xA2, 0xA3):
                    kind = "mem"            # [sym+k]
                elif ins.op == 0x8D:
                    kind = "addr"           # lea r, [reg+sym+k]
                else:
                    kind = "index"          # [reg+sym+k]
            else:
                kind = "addr"               # an immediate: the address
            acc[sym].append((ov - base, sv, kind, "%s %s+0x%x" % (obj, fn[:40], off), base))

    if o.get("--sites"):
        for sym, rows in sorted(acc.items()):
            if o["--sites"] in sym:
                for off, sv, kind, where, base in rows:
                    print("SITE %s+0x%x (0x%06x) retail 0x%06x %s %s" % (sym, off, base, sv, kind, where))
        return
    known = {}
    if o.get("--known") and os.path.exists(o["--known"]):
        for line in open(o["--known"]):
            line = line.split("#")[0].split()
            if len(line) >= 2:
                known[(line[0], " ".join(line[1:]))] = True

    # the retail base of each symbol: the vote of retail - offset
    rbase = {}
    for sym, rows in acc.items():
        c = collections.Counter(sv - off for off, sv, _k, _w, _b in rows)
        rbase[sym] = c.most_common(1)[0][0]
    # the constants (strings, floats, vtables): the link pools and folds them
    for sym in [s for s in acc if s.startswith(("??_", "__real@", "$SG"))]:
        del acc[sym]
    out = []
    for sym, rows in sorted(acc.items()):
        base = rows[0][4]
        size = size_of(base)
        # an address past the end (`&t[n].field`, the end of a loop) is
        # normal; a read or a write there is not
        past = [r for r in rows if r[0] >= size and r[2] in ("mem", "index")]
        ends = [r for r in rows if r[0] > size and r[2] not in ("mem", "index")]
        if ends and o["--span"]:
            offs = sorted({r[0] for r in ends})
            out.append(("END", sym, "size 0x%x, retail 0x%06x, addresses %s; e.g. %s" % (
                size, rbase[sym], " ".join("+0x%x" % x for x in offs[:8]), ends[0][3])))
        if past:
            offs = sorted({r[0] for r in past})
            out.append(("PAST", sym, "size 0x%x, retail 0x%06x, offsets %s; e.g. %s" % (
                size, rbase[sym], " ".join("+0x%x" % x for x in offs[:8]), past[0][3])))
        before = [r for r in rows if r[0] < 0 and r[2] == "mem"]
        if before:
            offs = sorted({r[0] for r in before})
            out.append(("BEFORE", sym, "retail 0x%06x, offsets %s; e.g. %s" % (
                rbase[sym], " ".join("-0x%x" % -x for x in offs[:8]), before[0][3])))
    # one symbol of ours, two retail objects
    for sym, rows in sorted(acc.items()):
        bases = collections.OrderedDict()
        for off, sv, kind, where, _b in rows:
            bases.setdefault(sv - off, where)
        if len(bases) > 1:
            out.append(("SPLIT", sym, "retail %s" % "; ".join(
                "0x%06x (%s)" % (b, w) for b, w in bases.items())))
    # one retail address, two symbols of ours (constant accesses only)
    by_addr = collections.defaultdict(dict)
    for sym, rows in acc.items():
        size = size_of(rows[0][4])
        for off, sv, kind, where, _b in rows:
            if kind == "mem" and 0 <= off < size:
                by_addr[sv].setdefault(sym, (off, where))
    seen = set()
    for sv, d in sorted(by_addr.items()):
        if len(d) < 2:
            continue
        key = tuple(sorted(d))
        if key in seen:
            continue
        seen.add(key)
        out.append(("MERGED", " ".join(key), "retail 0x%06x: %s" % (sv, "; ".join(
            "%s+0x%x (%s)" % (s, d[s][0], d[s][1]) for s in key))))
    if o["--span"]:
        # the retail address of the other globals: the comment of their
        # definition in the source (`int g_Name;  // 0xADDR`)
        known_at = set(rbase.values())
        for d in o.get("--src", "").split(","):
            if not d:
                continue
            for f in sorted(os.listdir(d)):
                if not f.endswith((".c", ".cpp", ".h")):
                    continue
                for line in open(os.path.join(d, f), errors="replace"):
                    m = re.match(r"(?!\s*(?:extern|#|//|return))[^/(]*?\b\w+\s*(?:\[[^\]]*\]\s*)*"
                                 r"(?:=[^;]*)?;\s*//\s*0x([0-9a-f]{6})\b", line)
                    if m:
                        known_at.add(int(m.group(1), 16))
        starts = sorted(known_at)
        for sym, rows in sorted(acc.items()):
            if not any(r[2] in ("index", "addr") for r in rows):
                continue
            size = size_of(rows[0][4])
            rb = rbase[sym]
            j = bisect.bisect_right(starts, rb)
            if j >= len(starts):
                continue
            gap = starts[j] - rb
            if gap > max(size, 4) and (gap - size) >= 4 and size >= 4:
                out.append(("SPAN", sym, "size 0x%x, retail 0x%06x, next of ours in retail at +0x%x" % (
                    size, rb, gap)))
    new = 0
    for kind, sym, text in out:
        k = (kind, sym)
        mark = "" if k not in known else " (known)"
        if kind not in ("SPAN", "END") and k not in known:
            new += 1
        print("%-6s %s: %s%s" % (kind, sym, text, mark))
    print("%d place(s) not in the known list" % new, file=sys.stderr)
    if o["--check"] and new:
        sys.exit(1)


if __name__ == "__main__":
    main()
