#!/usr/bin/env bash
# Link the game: dfbhd.exe from the objects of src/dfbhd/ (as dfbhd.dsp
# compiles them), with stubs for what is not written yet.
#
#   build/link.sh [dfbhd|dfbhdlc]   (inside the build container; `make link`)
#
# dfbhdlc: dfbhdlc.exe, the second build of the game, the LAN client
# (without the in-game browser and the host). It has the objects of dfbhd,
# with the objects of src/dfbhdlc/dfbhdlc.dsp (the files that are compiled
# with /D DFSRC_LC) in the place of the dfbhd objects of the same names. It
# does not import IBrowse.dll. The output is in
# src/built/Release/dfbhdlc-link/.
#
# The output is in src/built/Release/dfbhd-link/: dfbhd.exe, dfbhd.map,
# link.log, stubs.txt (the symbols that have a stub), and dfbhd.exe.rsp
# (the inputs of the link, for the scorer). progress/targets.py scores
# dfbhd.exe from this link and its map; stubs.obj and the import
# libraries are not scored (third_party).
#
# 1. The import libraries of binkw32.dll, APIClient.dll and IBrowse.dll,
#    which no SDK has, from src/dfbhd/implib/*.def (build/mkdef.py made
#    them from the retail DLLs).
# 2. A first link with /FORCE:UNRESOLVED gives the symbols that nothing
#    defines; build/mkstubs.py makes stubs.obj of them (int3 for each
#    function, space in .bss for each global).
# 3. The link with the stubs. A symbol defined twice (LNK4006, LNK2005)
#    is an error: two functions with one name.
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$REPO"
EXE=${1:-dfbhd}
case "$EXE" in dfbhd|dfbhdlc) ;; *) echo "usage: build/link.sh [dfbhd|dfbhdlc]" >&2; exit 1 ;; esac
OBJ=src/built/Release/dfbhd
LCOBJ=src/built/Release/dfbhdlc
OUT=src/built/Release/$EXE-link
mkdir -p "$OUT"
[ -f "$OBJ/dfbhd.lib.rsp" ] || { echo "link.sh: build dfbhd first (make)" >&2; exit 1; }
# the objects of the link, relative to $REPO, in the order of the library
# (dfbhd.dsp's order). dfbhdlc: the objects of dfbhdlc.dsp in the place
# of the dfbhd objects of the same names
objects() {
  tr -d '\r' < "$OBJ/dfbhd.lib.rsp" | grep -i '\.obj$' | sed 's|.*\\||' \
    | { if [ -n "$MODERN" ]; then grep -vix 'mixer\.obj'; else cat; fi; } \
    | while read -r o; do
        if [ "$EXE" = dfbhdlc ] && [ -f "$LCOBJ/$o" ]; then echo "$LCOBJ/$o"; else echo "$OBJ/$o"; fi
      done
}

# the objects, in the order of the library (dfbhd.dsp's order). The
# modern build (/D DFSRC_MODERN) has the C mixer of mixc.c in place of the
# assembly mixer: it does not link mixer.obj (docs/MODERN.md)
MODERN=""
case " $DFSRC_CFLAGS " in *" /D DFSRC_MODERN "*|*" /DDFSRC_MODERN "*) MODERN=1 ;; esac
objects > "$OUT/objs.txt"
while read -r o; do echo "$(dfsrc_wpath "$REPO/$o")"; done < "$OUT/objs.txt" > "$OUT/objs.rsp"

# 1. import libraries
IMPLIBS=$(for d in src/dfbhd/implib/*.def; do
  case "$EXE:$(basename "$d")" in dfbhdlc:IBrowse.def) ;; *) echo "$d" ;; esac; done)
for d in $IMPLIBS; do
  b=$(basename "$d" .def)
  run_lib /nologo /MACHINE:IX86 /DEF:"$(dfsrc_wpath "$REPO/$d")" \
    /OUT:"$(dfsrc_wpath "$REPO/$OUT/$b.lib")" > "$OUT/implib-$b.log" 2>&1 \
    || { cat "$OUT/implib-$b.log"; exit 1; }
  python3 build/implibfix.py "$OUT/$b.lib" >> "$OUT/implib-$b.log"
done

LIBS="kernel32.lib user32.lib gdi32.lib advapi32.lib comdlg32.lib ole32.lib shlwapi.lib
      winmm.lib wsock32.lib dsound.lib dinput8.lib d3d8.lib d3dx8.lib dplayx.lib dxguid.lib
      binkw32.lib APIClient.lib"
[ "$EXE" = dfbhdlc ] || LIBS="$LIBS IBrowse.lib"
# run_link sets LIB (the toolchain's and the DirectX SDK's): the import
# libraries of step 1 are found through /LIBPATH
# (not /OPT:NOREF: it would keep also the copies of functions that two
# files define under two names, which the scorer cannot place; the
# /INCLUDE:s of build/mkincludes.py keep the others)
# the sound mixer (src/dfbhd/mixer.asm) changes its own code: its sections
# _text is writable, as in the retail image (the modern build has no _text)
FLAGS="/nologo /SUBSYSTEM:WINDOWS /MACHINE:IX86"
[ -n "$MODERN" ] || FLAGS="$FLAGS /SECTION:_text,ERW"
# the modern build: 512 MB of mission memory (src/dfbhd/main.cpp) and more
# address space on 64-bit Windows (the community LAA patch)
[ -z "$MODERN" ] || FLAGS="$FLAGS /LARGEADDRESSAWARE"
FLAGS="$FLAGS /LIBPATH:$(dfsrc_wpath "$REPO/$OUT")"

# the functions that nothing calls yet stay in the image (build/mkincludes.py).
# Not in dfbhdlc.exe: every function of the game is written, and the link
# drops what its build does not call, as the retail link did
if [ "$EXE" = dfbhd ]; then
  python3 build/mkincludes.py "$OBJ" src/dfbhd "$OUT/includes.rsp"
  FLAGS="$FLAGS @$(dfsrc_wpath "$REPO/$OUT/includes.rsp")"
fi

# 2. what nothing defines
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/pass1.exe")" /FORCE:UNRESOLVED \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" $LIBS > "$OUT/pass1.log" 2>&1 || true
# the symbol: a C name follows "symbol"; a C++ one is the mangled name in
# the parentheses at the end of the line (the demangled form comes first)
tr -d '\r' < "$OUT/pass1.log" | grep 'unresolved external symbol' \
  | sed -E 's/.*unresolved external symbol ([^ ]+)$/\1/; s/.*\((\?[^()]+)\)$/\1/' \
  | sort -u > "$OUT/stubs.txt"
rm -f "$OUT/pass1.exe"
python3 build/mkstubs.py "$OUT/stubs.txt" "$OUT/stubs.obj" build/stubs-silent.txt

# 3. the link, with the resources of the game (dfbhd.rc: the icon, the
# dialogs of the video test and of the cinematic editor)
rc=0
# (a static library does not build its resources: compile the script here)
( cd src/dfbhd && run_rc /l 0x409 /d NDEBUG /fo"$(dfsrc_wpath "$REPO/$OUT/dfbhd.res")" dfbhd.rc ) \
  > "$OUT/rc.log" 2>&1 || { cat "$OUT/rc.log"; exit 1; }
RES="$(dfsrc_wpath "$REPO/$OUT/dfbhd.res")"
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/$EXE.exe")" /MAP:"$(dfsrc_wpath "$REPO/$OUT/$EXE.map")" \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" "$(dfsrc_wpath "$REPO/$OUT/stubs.obj")" $RES $LIBS \
  > "$OUT/link.log" 2>&1 || rc=$?
tr -d '\r' < "$OUT/link.log" | grep -v '^$' || true
if tr -d '\r' < "$OUT/link.log" | grep -qE 'LNK4006|LNK2005'; then
  echo "link.sh: a symbol is defined twice (above): two functions or globals have one name" >&2
  rc=1
fi
# what the scorer reads (ext/tools/progress.py): the inputs of the link
# with repository paths, beside the image and its map
if [ $rc -eq 0 ]; then
  # (relative to the image's directory, as the scorer reads them)
  { sed 's|^src/built/Release/|../|' "$OUT/objs.txt"
    echo "stubs.obj"; for d in $IMPLIBS; do echo "$(basename "$d" .def).lib"; done
  } > "$OUT/$EXE.exe.rsp"
  echo "link.sh: $OUT/$EXE.exe ($(wc -l < "$OUT/stubs.txt") stubs)"
fi
exit $rc
