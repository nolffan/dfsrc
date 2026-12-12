#!/usr/bin/env python3
"""The install scripts of a public archive (build/package.sh).

  build/mkinstall.py <outdir> <list of the archive's files> legacy|modern

A public archive holds only what we built and the open-source DLLs. The
install scripts copy the rest of the game directory from the player's own
copy of the game into the directory of the unpacked archive:

  linux-install.sh       a POSIX shell header, then the Perl of
                         build/game-scripts/install.pl (perl and its core
                         modules Digest::SHA and Compress::Raw::Zlib)
  mac-install.command    the same script, for the Perl of macOS
  windows-install.bat    cmd, which runs the PowerShell it carries
                         (build/game-scripts/windows-install.ps1; Windows
                         PowerShell 5.1, as every Windows 10 and 11 has)

The sources that the scripts accept:

  * the images of the two discs (the redump dumps that
    build/retail-files.txt names): .iso (2048-byte sectors), .bin, .img or
    .mdf (raw 2352- or 2448-byte sectors), or the .cue of a .bin;
  * the two discs, mounted (a drive, a mount point, or a copy of all the
    files of a disc);
  * an installed game directory (the retail install, or another copy that
    has the same files): its files are copied by name.

A disc is recognised by the volume label and the volume size of its ISO
9660 file system (an image), or by the files that it must hold (a mounted
disc). No image is hashed as a whole. Each file that a script writes is
checked: its size and its SHA-256 must be those of build/retail-files.txt.

The files are those of build/variant.sh's game directory: each file of the
install (game/ in build/retail-files.txt) into the directory, and the
movies (cd/DFBHD/) into dfbhd/. A file of the same name in the archive
(dfbhd.exe; binkw32.dll of a modern build) is ours, and is not written.
The mod tools (modtools/) are not installed.

The data for the scripts follows a marker line at the end of each script
(after __END__ in the Perl). Its lines:

  DFSRCINSTALL 1
  V legacy|modern   the build (a legacy build needs the disc in a drive)
  D <id> <volume blocks> <volume label> TAB <name of the dump>
  S <n> <id> <offset> <size> TAB <path on the disc>
      The disc's file n: where it starts in the image (2048-byte form), and
      the size its directory gives.
  F <size> <SHA-256> <copy|is> <req|opt> TAB <destination> TAB <names>
      A file to write. <names>: where it can be in an installed game
      directory, relative to it, separated by "|". opt: the game plays
      without it (the movies).
  R <id> <image offset> <length> <n> <offset in file n>
      The next byte range of the file (of disc <id>), joined in order:
      the file (copy), or its InstallShield data (is: chunks, each a 16-bit
      length and a raw deflate stream).
  E   the end of the file's ranges

Writes <outdir>/linux-install.sh, mac-install.command, windows-install.bat,
install-files.txt (the destinations, which the archive must not hold) and
install-sums.txt (their SHA-256, for the archive's SHA256SUMS).
"""
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "build"))
import discs  # noqa: E402

SCRIPTS = os.path.join(REPO, "build", "game-scripts")
MARKER = "__DFSRC_INSTALL_DATA__"



# The files of the retail install that the modern build does not use: the
# updater (UPDATE.EXE, its helper REVUPDAT.EXE and its settings UPDATE.WIZ).
# The modern build has no Update button, and NovaLogic's update servers are
# gone (docs/MODERN.md). build/variant.sh does not link them either.
MODERN_SKIP = {"update.exe", "revupdat.exe", "update.wiz"}

def main():
    if len(sys.argv) != 4 or sys.argv[3] not in ("legacy", "modern"):
        sys.exit(__doc__)
    outdir, listfile, kind = sys.argv[1], sys.argv[2], sys.argv[3]
    ours = {l.strip().lower() for l in open(listfile) if l.strip()}
    lst = discs.List()
    if not lst.sources:
        sys.exit("mkinstall: build/retail-files.txt has no S lines (build/discs.py scan)")

    # the disc files: n -> (id, offset, size, path)
    src = list(enumerate(lst.sources))

    def where(ident, off, n):
        for k, (i, path, start, size) in src:
            # (the movies' false sizes are larger than the real ones)
            if i == ident and start <= off and off + n <= start + size:
                return k, off - start
        sys.exit(f"mkinstall: {ident}:{off}:{n} is in no S file of build/retail-files.txt")

    data = ["DFSRCINSTALL 1", f"V {kind}"]
    for ident in discs.DISCS:
        d = lst.discs[ident]
        data.append(f"D {ident} {d.blocks} {d.label}\t{d.name}")
    for k, (i, path, start, size) in src:
        data.append(f"S {k} {i} {start} {size}\t{path}")

    dests, sums = [], []
    for f in sorted(lst.files, key=lambda f: f.path.lower()):
        if f.path.startswith("game/"):
            dest = f.path[5:]
            names = [dest]
            need = "req"
        elif f.path.lower().startswith("cd/dfbhd/"):
            base = f.path[9:]
            dest = "dfbhd/" + base
            # an installed game (its folder, or the cd/ of our retail
            # install beside game/), or a copy of the disc's DFBHD folder
            names = [dest, base, "../cd/DFBHD/" + base, "DFBHD/" + base]
            need = "opt"
        else:
            continue                        # modtools/: not installed
        if dest.lower() in ours:
            continue                        # ours, in the archive
        if kind == "modern" and dest.lower() in MODERN_SKIP:
            continue                        # the updater: not in the modern build
        if re.search(r"[\t|\"'`$\\%!]", dest):
            sys.exit(f"mkinstall: {dest}: a name the scripts do not handle")
        data.append(f"F {f.size} {f.sha} {f.kind} {need}\t{dest}\t{'|'.join(names)}")
        for ident, off, n in f.ranges:
            k, foff = where(ident, off, n)
            data.append(f"R {ident} {off} {n} {k} {foff}")
        data.append("E")
        dests.append(dest)
        sums.append(f"{f.sha}  {dest}")

    os.makedirs(outdir, exist_ok=True)
    perl = open(os.path.join(SCRIPTS, "install.pl")).read()
    if not perl.endswith("\n__END__\n"):
        sys.exit("mkinstall: install.pl must end with __END__ (the data follows it)")
    tail = MARKER + "\n" + "\n".join(data) + "\n"
    # linux-install.sh: sh finds perl, which skips to the #!perl line (-x)
    sh = ("#!/bin/sh\n"
          "# linux-install.sh -- copy the data of Delta Force: Black Hawk Down from\n"
          "# your own discs (or disc images, or installed game) into this directory.\n"
          "#   ./linux-install.sh --help\n"
          "perl -MDigest::SHA -MCompress::Raw::Zlib -e1 2>/dev/null || {\n"
          "    echo \"linux-install.sh: perl, with its modules Digest::SHA and Compress::Raw::Zlib,\" >&2\n"
          "    echo \"is needed: install the package perl (Debian, Ubuntu, Fedora, Arch)\" >&2; exit 1; }\n"
          "exec perl -x \"$0\" \"$@\"\n")
    with open(os.path.join(outdir, "linux-install.sh"), "w", newline="\n") as out:
        out.write(sh + perl + tail)
    os.chmod(os.path.join(outdir, "linux-install.sh"), 0o755)
    with open(os.path.join(outdir, "mac-install.command"), "w", newline="\n") as out:
        out.write(perl + tail)
    os.chmod(os.path.join(outdir, "mac-install.command"), 0o755)

    ps = open(os.path.join(SCRIPTS, "windows-install.ps1")).read()
    if not ps.isascii() or "#__DFSRC_PS__" in ps or MARKER in ps:
        sys.exit("mkinstall: windows-install.ps1 must be ASCII, without the markers")
    bat = BAT_HEADER + ["#__DFSRC_PS__"] + ps.splitlines() + ["#__DFSRC_PS__", MARKER] + data
    with open(os.path.join(outdir, "windows-install.bat"), "w", newline="\r\n") as out:
        out.write("\n".join(bat) + "\n")

    with open(os.path.join(outdir, "install-files.txt"), "w", newline="\n") as out:
        out.write("".join(d + "\n" for d in dests))
    with open(os.path.join(outdir, "install-sums.txt"), "w", newline="\n") as out:
        out.write("".join(s + "\n" for s in sums))
    print(f"   install scripts: {len(dests)} files from your copy of the game")


# cmd runs this. It never parses the lines from the first #__DFSRC_PS__ on
# (`exit /b` comes first). The PowerShell between the markers is written to
# a temporary .ps1 and run with -File, which gives it the dropped or typed
# paths as they are.
BAT_HEADER = r"""@echo off
rem windows-install.bat -- copy the data of Delta Force: Black Hawk Down
rem (with Team Sabre) from your own copy of the game into this folder.
rem
rem   Drop the two disc images (Black Hawk Down and Team Sabre, USA: .iso,
rem   .bin, .cue, .img or .mdf) onto this file, or put them in this folder
rem   and double-click it. You can also drop the two mounted discs (their
rem   drives), or the folder of an installed game. Then start dfbhd.exe.
rem
rem It checks each file that it writes (its SHA-256). It writes nothing
rem outside this folder.
setlocal
set "DFSRC_SELF=%~f0"
set "DFSRC_PS1=%TEMP%\dfsrc-install-%RANDOM%%RANDOM%.ps1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText($env:DFSRC_SELF); $m='#'+'__DFSRC_PS__'; $a=$t.IndexOf($m); $b=$t.IndexOf($m,$a+1); [IO.File]::WriteAllText($env:DFSRC_PS1,$t.Substring($a,$b-$a))"
if errorlevel 1 goto failed
powershell -NoProfile -ExecutionPolicy Bypass -File "%DFSRC_PS1%" "%~f0" %*
set "DFSRC_RC=%errorlevel%"
del "%DFSRC_PS1%" 2>nul
pause
exit /b %DFSRC_RC%
:failed
echo Could not start PowerShell.
pause
exit /b 1""".splitlines()

if __name__ == "__main__":
    main()
