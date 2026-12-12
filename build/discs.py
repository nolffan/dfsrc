#!/usr/bin/env python3
"""Install the retail game from your own disc images, and check it.

  build/discs.py install <outdir> [file ...]
  build/discs.py verify  <outdir>
  build/discs.py find    [file ...]
  build/discs.py scan    [file ...]

The retail game is Delta Force: Black Hawk Down (USA, V1.5.0.11) with its
expansion Team Sabre (USA, V1.2.0.0) installed over it, from the redump
dumps of the two discs (both "v1.5.0.5"). No part of it is in this
repository. build/retail-files.txt is the list of its files: for each file,
its size, its SHA-256, and where its bytes are on a disc. This script uses
that list and nothing else to install the game, as the two setups do.

The files are the ones you give on the command line. If you give no files,
the script looks in $DFSRC_ISOS, or else in isos/ at the root of the
repository. Each disc image can be:

  .7z    the redump archive, which holds the .bin and the .cue (it is read
         in place; nothing is unpacked to the disk)
  .cue   a cue sheet: the .bin it names is used
  .bin   a raw image, 2352-byte MODE1 sectors (the redump dump)
  .iso   a plain image, 2048-byte sectors

A disc is recognised by the volume label and the volume size of its file
system. Both discs have the label "DFBHD"; their sizes differ. Each image
must also be one of the known-good dumps in isos/SHA256SUMS (the .7z, the
.bin and the .cue, or the .iso made from the .bin): `install` hashes it and
stops if it is not. DFSRC_IMAGE_CHECK=0 skips that check; then the install
is correct only if every file matches the list, which is always checked.

The setups store the files in InstallShield cabinets (data2.cab; engine
9.1). A file in a cabinet is a run of chunks, each a 16-bit length and a
raw deflate stream (`is`). Some files are on the disc as they are (`copy`).
The list gives the byte ranges of the disc image ("W" lines), so `install`
reads no file system and no cabinet header. `scan` reads them, and writes
the list again from the discs.

What the setups install (read from their data1.hdr):

  Black Hawk Down   setup type "Large Install": the "Program Executable
                    Files" group (25 files in data2.cab) and the "Data"
                    group (dfbhdlc.exe, a second build of the game, on the
                    disc), all to <TARGETDIR>. "Small Install" is the same
                    without dfbhdlc.exe.
  Team Sabre        setup type "Small Install" (its only one): its
                    "Program Executable Files" group (6 files), to the
                    <TARGETDIR> of Black Hawk Down. Its menumus.sbf,
                    Startup.htm and UPDATE.WIZ replace those of Black Hawk
                    Down.

The game plays its three movies from the disc (<CD>\\DFBHD\\DFBHDi.bik,
DFBHDm.bik, DFBHDo.bik); no setup installs them. They are the same on both
discs. The disc's directory gives each one a false size, about ten times
the real one (the files overlap each other and the files after them on the
disc). The real size is in the Bink header: the file ends where the next
file on the disc starts. `install` writes them to <outdir>/cd/DFBHD/.

The mod tools are the MODTools folder of the Team Sabre disc. No setup
copies them. `install` writes them, as they are, into <outdir>/modtools/.

`install` writes the game into <outdir>/game/ and the movies into
<outdir>/cd/ (the build uses out/retail/dfbhd-ts-usa/). A file that is
already correct stays. Each file is written to <name>.part, checked, and
then renamed. At the end the script writes <outdir>/MANIFEST.txt (each file
and the disc it came from) and <outdir>/.retail-files, a copy of the list
that it installed. `verify` checks every file of <outdir> against the list:
all the files must be there, with the correct size and SHA-256. Exit status
0 if they are, 1 if not. `find` shows which file is which disc.

Exit status 3 if a disc image is missing or is not a known-good dump: the
message tells you what to supply.
"""
import hashlib
import os
import re
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sevenzip  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIST = os.path.join(REPO, "build", "retail-files.txt")
SUMS = os.path.join(REPO, "isos", "SHA256SUMS")
SECTOR = 2048
RAW_SECTOR = 2352
RAW_HEAD = 16                               # sync (12) + header (4), MODE1
SYNC = b"\x00" + b"\xff" * 10 + b"\x00"
CHUNK = 1 << 20
EXTS = (".7z", ".cue", ".bin", ".iso")      # the order they are looked at in
DISCS = ("bhd", "ts")                       # the order of the install
RELEASE = "dfbhd-ts-usa"


class Disc:
    """One disc image of the list ("D")."""
    def __init__(self, ident, label, blocks, size, sha, name):
        self.id, self.label, self.blocks = ident, label, blocks
        self.size, self.sha, self.name = size, sha, name


class File:
    """One file of the install ("F"), and its way ("W": kind, ranges)."""
    def __init__(self, path, size, sha):
        self.path, self.size, self.sha = path, size, sha
        self.kind, self.ranges = None, []


class List:
    def __init__(self, path=LIST):
        self.discs, self.files, self.sources = {}, [], []
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            f = line.split("\t")
            if f[0] == "D":
                self.discs[f[1]] = Disc(f[1], f[2], int(f[3]), int(f[4]), f[5], f[6])
            elif f[0] == "F":
                self.files.append(File(f[1], int(f[2]), f[3]))
            elif f[0] == "S":
                self.sources.append((f[1], f[2], int(f[3]), int(f[4])))
            elif f[0] == "W":
                self.files[-1].kind = f[1]
                for r in f[2].split():
                    ident, off, n = r.split(":")
                    self.files[-1].ranges.append((ident, int(off), int(n)))
            else:
                sys.exit(f"discs.py: {path}: an unknown line: {line[:60]}")


# --- disc images ------------------------------------------------------------

def cue_bin(path):
    """The .bin a cue sheet names (one MODE1 data track)."""
    text = open(path, encoding="latin-1").read()
    m = re.search(r'^\s*FILE\s+"([^"]+)"', text, re.M | re.I)
    if not m or not re.search(r"TRACK\s+01\s+MODE1/(2352|2048)", text, re.I):
        raise ValueError("not a cue sheet of one MODE1 data track")
    return os.path.join(os.path.dirname(path), m.group(1))


class Image:
    """The 2048-byte user data of one disc image, read from any of the
    accepted formats. Reads that go forward are cheap in all of them; a .7z
    starts to decompress again for a read that goes back."""

    def __init__(self, path):
        self.path, self.label = path, os.path.basename(path)
        self.archive = self.member = self.stream = self.f = None
        src = path
        if path.lower().endswith(".cue"):
            src = cue_bin(path)
        if path.lower().endswith(".7z"):
            self.archive = sevenzip.Archive(path)
            bins = [(n, s) for n, s in self.archive.names()
                    if n.lower().endswith((".bin", ".iso"))]
            if len(bins) != 1:
                raise ValueError("not one .bin or .iso in the archive")
            self.member, self.length = bins[0]
        else:
            self.f = open(src, "rb")
            self.length = os.path.getsize(src)
        self.pos, self.buf, self.tail = 0, b"", None
        self._rewind()
        head = self._read(len(SYNC))
        self.raw = head == SYNC and self.length % RAW_SECTOR == 0
        self._rewind()

    def _rewind(self):
        if self.archive:
            self.stream = self.archive.read(self.member)
            self.buf = b""
        else:
            self.f.seek(0)
        self.pos = 0

    def _seek(self, raw_off):
        if raw_off < self.pos:
            self._rewind()
        if self.archive:
            while self.pos < raw_off:      # forward: read and drop
                if not self.buf:
                    self.buf = next(self.stream, b"")
                    if not self.buf:
                        raise EOFError
                n = min(len(self.buf), raw_off - self.pos)
                self.buf = self.buf[n:]
                self.pos += n
        else:
            self.f.seek(raw_off)
            self.pos = raw_off

    def _read(self, n):
        if not self.archive:
            b = self.f.read(n)
            self.pos += len(b)
            return b
        out = []
        while n:
            if not self.buf:
                self.buf = next(self.stream, b"")
                if not self.buf:
                    break
            piece, self.buf = self.buf[:n], self.buf[n:]
            out.append(piece)
            n -= len(piece)
            self.pos += len(piece)
        return b"".join(out)

    def chunks(self, off, n):
        """The user data bytes off .. off + n, in chunks."""
        if not self.raw:
            self._seek(off)
            while n:
                b = self._read(min(CHUNK, n))
                if not b:
                    raise EOFError
                n -= len(b)
                yield b
            return
        sec, within = divmod(off, SECTOR)
        per = CHUNK // SECTOR
        while n:
            if self.tail and self.tail[0] == sec:
                # the last sector read before: the files of a cabinet
                # share sectors, and going back to it would make a .7z
                # decompress again from its start
                data = self.tail[1]
            else:
                # only the sectors still needed, for the same reason
                count = min(per, (within + n + SECTOR - 1) // SECTOR)
                self._seek(sec * RAW_SECTOR)
                buf = self._read(RAW_SECTOR * count)
                if len(buf) < RAW_SECTOR:
                    raise EOFError
                buf = buf[:len(buf) - len(buf) % RAW_SECTOR]
                data = b"".join(buf[i + RAW_HEAD:i + RAW_HEAD + SECTOR]
                                for i in range(0, len(buf), RAW_SECTOR))
                self.tail = (sec + len(data) // SECTOR - 1, data[-SECTOR:])
            sec += len(data) // SECTOR
            piece = data[within:within + n]
            within = 0
            n -= len(piece)
            yield piece

    def read(self, off, n):
        return b"".join(self.chunks(off, n))

    def volume(self):
        """(volume label, volume size in blocks) of its ISO 9660 file system."""
        pvd = self.read(16 * SECTOR, SECTOR)
        if pvd[1:6] != b"CD001" or pvd[0] != 1:
            return None
        return pvd[40:72].decode("ascii", "replace").rstrip(), struct.unpack_from("<I", pvd, 80)[0]

    def sources(self):
        """The files the image is made of (the .cue and its .bin, or one file)."""
        if self.path.lower().endswith(".cue"):
            return [self.path, cue_bin(self.path)]
        return [self.path]


def read_ranges(images, ranges):
    for ident, off, n in ranges:
        yield from images[ident].chunks(off, n)


def inflate_chunks(gen):
    """An InstallShield compressed file: chunks of a 16-bit length and a raw
    deflate stream."""
    buf = b""
    while True:
        while len(buf) < 2:
            more = next(gen, None)
            if more is None:
                if buf:
                    raise EOFError
                return
            buf += more
        n, = struct.unpack_from("<H", buf)
        while len(buf) < 2 + n:
            more = next(gen, None)
            if more is None:
                raise EOFError
            buf += more
        z = zlib.decompressobj(-15)
        out = z.decompress(buf[2:2 + n])
        if not z.eof:
            raise ValueError("a chunk is not a whole deflate stream")
        yield out
        buf = buf[2 + n:]


def file_data(images, kind, ranges):
    gen = read_ranges(images, ranges)
    return gen if kind == "copy" else inflate_chunks(gen)


# --- finding the discs ------------------------------------------------------

def candidates(args):
    """The files to look at: the arguments, or the files in $DFSRC_ISOS or
    isos/ (and the directories given)."""
    if args:
        out = []
        for a in args:
            out += candidates_in(a) if os.path.isdir(a) else [a]
        return out
    return candidates_in(os.environ.get("DFSRC_ISOS") or os.path.join(REPO, "isos"))


def candidates_in(d):
    if not os.path.isdir(d):
        return []
    order = {e: i for i, e in enumerate(EXTS)}
    names = [n for n in os.listdir(d) if os.path.splitext(n)[1].lower() in order]
    names.sort(key=lambda n: (order[os.path.splitext(n)[1].lower()], n))
    return [os.path.join(d, n) for n in names]


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(CHUNK), b""):
            h.update(b)
    return h.hexdigest()


def known_sums():
    """{SHA-256: name} of the known-good dumps (isos/SHA256SUMS)."""
    sums = {}
    if os.path.isfile(SUMS):
        for line in open(SUMS, encoding="utf-8"):
            m = re.match(r"([0-9a-f]{64}) [ *](.+)$", line.strip())
            if m:
                sums[m.group(1)] = m.group(2)
    return sums


def check_image(img, sums, say):
    """None if every file the image is made of is a known-good dump, or
    else the reason."""
    for p in img.sources():
        h = sha256_file(p)
        if h not in sums:
            return f"{os.path.basename(p)} (SHA-256 {h}) is not in isos/SHA256SUMS"
        say(f"      {os.path.basename(p)}: SHA-256 OK ({sums[h]})")
    return None


def identify(lst, paths, quiet=False, check=False):
    """({id: image} of the discs among `paths`, the first found for each;
    {id: reason} of the discs found that are not known-good dumps)."""
    say = (lambda s: None) if quiet else print
    found, bad, seen = {}, {}, set()
    sums = known_sums() if check else None
    for p in paths:
        if all(i in found for i in DISCS):
            break
        try:
            real = os.path.realpath(cue_bin(p) if p.lower().endswith(".cue") else p)
        except (OSError, ValueError):
            real = p
        if real in seen:
            continue
        seen.add(real)
        try:
            img = Image(p)
            vol = img.volume()
        except (OSError, ValueError, EOFError, KeyError) as e:
            say(f"   {os.path.basename(p)}: not read ({e})")
            continue
        for i in DISCS:
            d = lst.discs[i]
            if i not in found and vol == (d.label, d.blocks):
                say(f"   {os.path.basename(p)}: {d.name}")
                why = check_image(img, sums, say) if check else None
                if why:
                    bad[i] = why
                    say(f"      {why}")
                    break
                bad.pop(i, None)
                found[i] = img
                break
        else:
            say(f"   {os.path.basename(p)}: not a disc of this release")
    return found, bad


def missing_message(lst, found, bad):
    lines = ["error: the retail game's disc images are missing or are not the known-good dumps."]
    for i in DISCS:
        d = lst.discs[i]
        if i in found:
            continue
        if i in bad:
            lines.append(f"  {d.name}: {bad[i]}")
        else:
            lines.append(f"  {d.name} (volume label \"{d.label}\", {d.blocks} blocks): not found")
    lines += [
        "Put the redump dumps of both discs in isos/ at the root of the repository",
        "(a hard link is good: ln <file> isos/), or set DFSRC_ISOS=<directory>. Each",
        "one can be the redump .7z, its .bin with its .cue, or a .iso of it; isos/SHA256SUMS",
        "lists the known-good files. DFSRC_IMAGE_CHECK=0 accepts another image whose",
        "files are correct. See docs/BUILDING.md, \"What you need\".",
    ]
    return "\n".join(lines)


# --- install and verify -----------------------------------------------------

def correct(path, f):
    return os.path.isfile(path) and os.path.getsize(path) == f.size and \
        sha256_file(path) == f.sha


def install(outdir, args):
    lst = List()
    check = os.environ.get("DFSRC_IMAGE_CHECK", "1") != "0"
    found, bad = identify(lst, candidates(args), check=check)
    if any(i not in found for i in DISCS):
        print(missing_message(lst, found, bad), file=sys.stderr)
        return 3
    os.makedirs(outdir, exist_ok=True)
    stamp = os.path.join(outdir, ".retail-files")
    if os.path.exists(stamp):
        os.unlink(stamp)                   # not whole until the end
    written = kept = 0
    # in the order of their data: one pass forward through each image
    order = {i: n for n, i in enumerate(DISCS)}
    files = sorted(lst.files, key=lambda f: [(order[i], o) for i, o, _n in f.ranges])
    origin = {}
    for f in files:
        origin[f.path] = lst.discs[f.ranges[0][0]].name
        dest = os.path.join(outdir, f.path)
        if correct(dest, f):
            kept += 1
            continue
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        part = dest + ".part"
        h, size = hashlib.sha256(), 0
        try:
            with open(part, "wb") as out:
                for b in file_data(found, f.kind, f.ranges):
                    h.update(b)
                    size += len(b)
                    out.write(b)
        except (EOFError, ValueError, zlib.error) as e:
            os.unlink(part)
            print(f"error: {f.path}: cannot read it from {origin[f.path]} ({e or 'it ends too soon'}): "
                  f"the image is not a whole, correct copy", file=sys.stderr)
            return 1
        if size != f.size or h.hexdigest() != f.sha:
            os.unlink(part)
            print(f"error: {f.path} from {origin[f.path]} is not the retail file "
                  f"(SHA-256 {h.hexdigest()}, the list has {f.sha}): the image is not "
                  f"a correct copy", file=sys.stderr)
            return 1
        os.replace(part, dest)
        written += 1
    with open(os.path.join(outdir, "MANIFEST.txt"), "w") as m:
        m.write(f"# {RELEASE}: where each file came from (build/discs.py)\n")
        for p in sorted(origin, key=str.lower):
            m.write(f"{p}\t{origin[p]}\n")
    with open(LIST, "rb") as src, open(stamp, "wb") as out:
        out.write(src.read())
    print(f"   {written} files written, {kept} already correct -> {outdir}")
    return 0


def verify(outdir):
    lst = List()
    bad = []
    want = {f.path for f in lst.files} | {"MANIFEST.txt", ".retail-files"}
    for f in lst.files:
        p = os.path.join(outdir, f.path)
        if not os.path.isfile(p):
            bad.append(f"missing  {f.path}")
        elif os.path.getsize(p) != f.size or sha256_file(p) != f.sha:
            bad.append(f"changed  {f.path}")
    for top, _dirs, names in os.walk(outdir):
        for n in names:
            rel = os.path.relpath(os.path.join(top, n), outdir).replace(os.sep, "/")
            if rel not in want:
                bad.append(f"extra    {rel}")
    for line in bad:
        print(f"   {line}")
    if bad:
        return 1
    print(f"   all {len(lst.files)} files match build/retail-files.txt")
    return 0


# --- scan: the list, written again from the discs -----------------------------

class Iso:
    """The file system of an image: {path: (extent, size)}. The Joliet
    directory when the disc has one (the long names that setup and the
    game use), or else the ISO 9660 one (8.3 names)."""
    def __init__(self, img):
        self.img, self.files = img, {}
        root, self.joliet = None, False
        for sec in range(16, 32):
            vd = img.read(sec * SECTOR, SECTOR)
            if vd[1:6] != b"CD001" or vd[0] == 255:
                break
            if vd[0] == 1 and root is None:
                root = vd[156:190]
            elif vd[0] == 2 and vd[88:91] in (b"%/@", b"%/C", b"%/E"):
                root, self.joliet = vd[156:190], True
                break
        self._walk(*struct.unpack_from("<I4xI", root, 2), "")

    def _walk(self, extent, size, prefix):
        data = self.img.read(extent * SECTOR, size)
        p = 0
        while p < len(data):
            n = data[p]
            if n == 0:                      # the rest of the sector is empty
                p = (p // SECTOR + 1) * SECTOR
                continue
            ext, sz = struct.unpack_from("<I4xI", data, p + 2)
            flags, nl = data[p + 25], data[p + 32]
            name = data[p + 33:p + 33 + nl]
            p += n
            if name in (b"\0", b"\1"):
                continue
            name = name.decode("utf-16-be" if self.joliet else "latin-1").split(";")[0]
            if flags & 2:
                self._walk(ext, sz, prefix + name + "/")
            else:
                self.files[prefix + name] = (ext, sz)

    def find(self, path):
        for k, v in self.files.items():
            if k.lower() == path.lower():
                return k, v
        raise KeyError(path)


class Cab:
    """What a setup installs, from its data1.hdr (InstallShield 9: the
    layout of unshield's version 6 and later headers, and rez's
    tools/ishdr.py for setup types, components and file groups)."""
    def __init__(self, data):
        self.d = data
        if data[:4] != b"ISc(":
            raise ValueError("not an InstallShield cabinet header")
        self.cd, = struct.unpack_from("<I", data, 12)
        (fto, _a, _b, _c, ndir, _d, _e, nfile, fto2) = struct.unpack_from("<9I", data, self.cd + 0xc)
        self.fto, self.fto2 = fto, fto2
        table = [self.u32(fto + 4 * i) for i in range(ndir)]
        self.dirs = [self.str(fto + table[i]) for i in range(ndir)]
        self.groups = {}
        for desc in self.chain(0x3e):
            first, last = struct.unpack_from("<II", data, self.cd + desc + 0x16)
            self.groups[self.str(self.u32(desc))] = (first, last, self.opt(desc + 0x3a))
        self.components = {}
        for desc in self.chain(0x3e + 4 * 71):
            n, = struct.unpack_from("<H", data, self.cd + desc + 4 + 0x6b)
            tab = self.u32(desc + 4 + 0x6b + 2)
            self.components[self.str(self.u32(desc))] = \
                [self.str(self.u32(tab + 4 * i)) for i in range(n)]
        self.setup_types = {}
        count, tab = self.u32(self.u32(0x276)), self.u32(self.u32(0x276) + 4)
        for i in range(count):
            desc = self.u32(tab + 4 * i)
            n, ctab = self.u32(desc + 12), self.u32(desc + 16)
            self.setup_types[self.str(self.u32(desc))] = \
                [self.str(self.u32(ctab + 4 * j)) for j in range(n)]

    def u32(self, off):
        return struct.unpack_from("<I", self.d, self.cd + off)[0]

    def str(self, off):
        o = self.cd + off
        return self.d[o:self.d.index(b"\0", o)].decode("latin-1")

    def opt(self, off):
        v = self.u32(off)
        return self.str(v) if v else ""

    def chain(self, base):
        out = []
        for i in range(71):
            node = self.u32(base + 4 * i)
            while node:
                _name, desc, node = struct.unpack_from("<III", self.d, self.cd + node)
                out.append(desc)
        return out

    def files(self, setup_type):
        """[(group, target, name, flags, size, compressed size, data offset,
        volume)] of the files the setup type installs."""
        out = []
        for comp in self.setup_types[setup_type]:
            for g in self.components[comp]:
                first, last, target = self.groups[g]
                if target == "<DISK1TARGET>":
                    continue                # setup's own files, for its media
                for i in range(first, last + 1):
                    p = self.cd + self.fto + self.fto2 + i * 0x57
                    flags, size, csize, off = struct.unpack_from("<HQQQ", self.d, p)
                    name_off, di = struct.unpack_from("<IH", self.d, p + 0x3a)
                    vol, = struct.unpack_from("<H", self.d, p + 0x55)
                    if flags & 8:           # invalid
                        continue
                    if flags & 3:
                        raise ValueError(f"file {i}: split or obfuscated, not supported")
                    name = self.str(self.fto + name_off)
                    if self.dirs[di]:
                        name = self.dirs[di] + "\\" + name
                    out.append((g, target, name, flags, size, csize, off, vol))
        return out


# Each disc: (its id, its name, its setup folder, the setup type installed)
SETUPS = [
    ("bhd", "Delta Force - Black Hawk Down (USA) (v1.5.0.5)", "DFBHD", "Large Install"),
    ("ts", "Delta Force - Black Hawk Down - Team Sabre (USA) (v1.5.0.5)", "DFBHDTS", "Small Install"),
]
MOVIES = ["DFBHD/DFBHDi.bik", "DFBHD/DFBHDm.bik", "DFBHD/DFBHDo.bik"]
MOVIE_DISC = "bhd"
MODTOOLS, MODTOOLS_DISC = "MODTools", "ts"
HEAD = """\
## The retail game the build takes its data from: Delta Force: Black Hawk
## Down (USA, V1.5.0.11), as its setup installs it ("Large Install"), with
## its expansion Team Sabre (USA, V1.2.0.0) installed over it, the movies
## the game plays from the disc, and the mod tools of the Team Sabre disc.
## This list holds no game data. It tells build/discs.py (`make retail`)
## which bytes of which disc image make each file, and what each file must
## be (its size and SHA-256).
## `build/discs.py scan` writes it again from the discs.
##
## D <id> <volume label> <volume blocks> <image size> <image SHA-256> <redump name>
##   One disc image. A disc image is recognised by its volume label and its
##   volume size (blocks of 2048 bytes). The image size and SHA-256 are those
##   of the .iso made from the redump .bin (2048-byte sectors).
## F <path> <size> <SHA-256>
##   One installed file: its path in the install (game/: the game directory;
##   cd/: the files the game reads from the disc; modtools/: the Team Sabre
##   disc's MODTools folder), its size and SHA-256.
## W copy|is <id>:<offset>:<length> ...
##   How to read the file before it: those byte ranges of the images (of a
##   disc image's 2048-byte-sector form), joined, are the file (copy), or
##   the InstallShield cabinet data that it is stored as (is: a run of
##   chunks, each a 16-bit length and a raw deflate stream).
## S <id> <path on the disc> <offset> <size>
##   One file of a disc's file system that holds the bytes of the "W"
##   ranges: where it starts in the disc image, and the size the disc's
##   directory gives it (the movies' are false). The install scripts of a
##   public archive (build/mkinstall.py) read a mounted disc with them.
## The fields are separated by one TAB.
"""


def scan(args):
    """Write build/retail-files.txt again from the two disc images."""
    lst_discs = {i: name for i, name, _f, _t in SETUPS}
    found = {}
    for p in candidates(args):
        try:
            img = Image(p)
            vol = img.volume()
        except (OSError, ValueError, EOFError, KeyError):
            continue
        for i, name, folder, _t in SETUPS:
            if i not in found and vol and vol[0] == "DFBHD":
                try:
                    Iso(img).find(folder + "/data1.hdr")
                except KeyError:
                    continue
                found[i] = (img, vol)
                print(f"   {os.path.basename(p)}: {name}")
                break
    if any(i not in found for i in lst_discs):
        sys.exit("discs.py scan: give both disc images")
    lines = [HEAD]
    for i, name, _f, _t in SETUPS:
        img, (label, blocks) = found[i]
        h, size = hashlib.sha256(), 0
        for b in img.chunks(0, blocks * SECTOR):
            h.update(b)
            size += len(b)
        lines.append(f"D\t{i}\t{label}\t{blocks}\t{size}\t{h.hexdigest()}\t{name}\n")
    files = {}                              # lower-case path -> (path, kind, ranges)
    sources = {}                            # (id, lower-case path) -> S line

    def source(i, real, ext, size):
        sources[(i, real.lower())] = f"S\t{i}\t{real}\t{ext * SECTOR}\t{size}\n"

    for i, _name, folder, stype in SETUPS:
        img = found[i][0]
        iso = Iso(img)
        _, (hext, hsize) = iso.find(folder + "/data1.hdr")
        cab = Cab(img.read(hext * SECTOR, hsize))
        cabs = {}
        for g, target, name, flags, size, csize, off, vol in cab.files(stype):
            if target != "<TARGETDIR>":
                raise ValueError(f"{name}: installed to {target}")
            path = "game/" + name.replace("\\", "/")
            if flags & 4:                   # compressed, in data<vol>.cab
                if vol not in cabs:
                    real, cabs[vol] = iso.find(f"{folder}/data{vol}.cab")
                    source(i, real, *cabs[vol])
                cext, clen = cabs[vol]
                if off + csize > clen:
                    raise ValueError(f"{name}: beyond the end of data{vol}.cab")
                files[path.lower()] = (path, "is", [(i, cext * SECTOR + off, csize)])
            else:                           # on the disc, beside setup
                real, (ext, sz) = iso.find(f"{folder}/{name}")
                source(i, real, ext, sz)
                if sz != size:
                    raise ValueError(f"{name}: {sz} bytes on the disc, {size} in the header")
                files[path.lower()] = (path, "copy", [(i, ext * SECTOR, size)])
    img = found[MOVIE_DISC][0]
    iso = Iso(img)
    for m in MOVIES:
        real, (ext, false_size) = iso.find(m)
        source(MOVIE_DISC, real, ext, false_size)
        head = img.read(ext * SECTOR, 8)
        if head[:3] != b"BIK":
            raise ValueError(f"{m}: not a Bink file")
        size = struct.unpack_from("<I", head, 4)[0] + 8
        path = "cd/" + real
        files[path.lower()] = (path, "copy", [(MOVIE_DISC, ext * SECTOR, size)])
    # The mod tools: the disc's MODTools folder, as it is (no setup copies
    # it; the player copies it from the disc)
    img = found[MODTOOLS_DISC][0]
    for real, (ext, size) in sorted(Iso(img).files.items()):
        if real.lower().startswith(MODTOOLS.lower() + "/"):
            path = "modtools/" + real[len(MODTOOLS) + 1:]
            source(MODTOOLS_DISC, real, ext, size)
            files[path.lower()] = (path, "copy", [(MODTOOLS_DISC, ext * SECTOR, size)])
    lines += [sources[k] for k in sorted(sources)]
    images = {i: found[i][0] for i in found}
    for _k, (path, kind, ranges) in sorted(files.items()):
        h, size = hashlib.sha256(), 0
        for b in file_data(images, kind, ranges):
            h.update(b)
            size += len(b)
        rs = " ".join(f"{i}:{o}:{n}" for i, o, n in ranges)
        lines.append(f"F\t{path}\t{size}\t{h.hexdigest()}\n")
        lines.append(f"W\t{kind}\t{rs}\n")
        print(f"   {size:11} {path}")
    with open(LIST, "w", encoding="utf-8") as out:
        out.writelines(lines)
    print(f"   {len(files)} files -> {os.path.relpath(LIST, REPO)}")
    return 0


def main():
    a = sys.argv[1:]
    if a[:1] == ["install"] and len(a) >= 2:
        return install(a[1], a[2:])
    if a[:1] == ["verify"] and len(a) == 2:
        return verify(a[1])
    if a[:1] == ["scan"]:
        return scan(a[1:])
    if a[:1] == ["find"]:
        lst = List()
        found, bad = identify(lst, candidates(a[1:]), check=True)
        if any(i not in found for i in DISCS):
            print(missing_message(lst, found, bad), file=sys.stderr)
            return 3
        return 0
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
