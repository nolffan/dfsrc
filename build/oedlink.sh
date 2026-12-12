#!/usr/bin/env bash
# Link the object editor: df4oed.exe from the objects of src/df4oed/ (as
# df4oed.dsp compiles them), with stubs for what is not written yet.
#
#   build/oedlink.sh       (inside the build container; `make link`)
#
# The output is in src/built/Release/df4oed-link/: df4oed.exe, df4oed.map,
# link.log, stubs.txt (the symbols that have a stub), and df4oed.exe.rsp
# (the inputs of the link, for the scorer). progress/targets.py scores
# df4oed.exe from this link and its map; stubs.obj is not scored
# (third_party).
#
# The steps are those of build/medlink.sh (the mission editor), with the
# linker of Visual C++ .NET 2002 (link 7.00.9466, CL_REV=7.00):
#
# 1. The resources (src/df4oed/df4oed.rc).
# 2. A first link with /FORCE:UNRESOLVED gives the symbols that nothing
#    defines; build/mkstubs.py makes stubs.obj of them.
# 3. The link with the stubs. A symbol defined twice is an error.
#
# The link is /OPT:REF, as the retail link, and the objects are compiled
# /Gy: the functions that the editor does not call (of the files that it
# shares with the game, and the static functions that the compiler puts
# in place and also emits) are not in the image. The /INCLUDE:s of
# build/mkincludes.py keep the functions of src/df4oed/ that have an
# address of the editor (0x401000..0x4881a0), also when nothing calls
# them yet.
set -euo pipefail
export CL_REV=7.00
source "$(dirname "$0")/env.sh"
cd "$REPO"
OBJ=src/built/Release/df4oed
OUT=src/built/Release/df4oed-link
mkdir -p "$OUT"
[ -f "$OBJ/df4oed.lib.rsp" ] || { echo "oedlink.sh: build df4oed first (make)" >&2; exit 1; }

# the objects of the library, in the order of df4oed.dsp (the retail order)
tr -d '\r' < "$OBJ/df4oed.lib.rsp" | grep -i '\.obj$' | sed 's|.*\\||' > "$OUT/order.txt"
while read -r o; do echo "$(dfsrc_wpath "$REPO/$OBJ/$o")"; done < "$OUT/order.txt" > "$OUT/objs.rsp"

# 1. the resources
run_rc /l 0x409 /d NDEBUG /i "$(dfsrc_wpath "$REPO/src/df4oed")" \
  /fo"$(dfsrc_wpath "$REPO/$OUT/df4oed.res")" \
  "$(dfsrc_wpath "$REPO/src/df4oed/df4oed.rc")" > "$OUT/rc.log" 2>&1 \
  || { cat "$OUT/rc.log"; exit 1; }

LIBS="kernel32.lib user32.lib gdi32.lib advapi32.lib comdlg32.lib shell32.lib
      shlwapi.lib winmm.lib d3d8.lib d3dx8.lib"
FLAGS="/nologo /SUBSYSTEM:WINDOWS /MACHINE:IX86 /OPT:REF"

# the functions that nothing calls yet stay in the image (build/mkincludes.py)
python3 build/mkincludes.py "$OBJ" src/df4oed "$OUT/includes.rsp" 401000 4881a0 > /dev/null
FLAGS="$FLAGS @$(dfsrc_wpath "$REPO/$OUT/includes.rsp")"

# 2. what nothing defines
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/pass1.exe")" /FORCE:UNRESOLVED \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" $LIBS > "$OUT/pass1.log" 2>&1 || true
tr -d '\r' < "$OUT/pass1.log" | grep 'unresolved external symbol' \
  | sed -E 's/ referenced in function .*$//' \
  | sed -E 's/.*unresolved external symbol ([^ ]+)$/\1/; s/.*\((\?[^()]+)\)$/\1/' \
  | sort -u > "$OUT/stubs.txt"
rm -f "$OUT/pass1.exe"
python3 build/mkstubs.py "$OUT/stubs.txt" "$OUT/stubs.obj"

# 3. the link
rc=0
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/df4oed.exe")" /MAP:"$(dfsrc_wpath "$REPO/$OUT/df4oed.map")" \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" "$(dfsrc_wpath "$REPO/$OUT/stubs.obj")" \
  "$(dfsrc_wpath "$REPO/$OUT/df4oed.res")" $LIBS \
  > "$OUT/link.log" 2>&1 || rc=$?
tr -d '\r' < "$OUT/link.log" | grep -v '^$' || true
if tr -d '\r' < "$OUT/link.log" | grep -qE 'LNK4006|LNK2005'; then
  echo "oedlink.sh: a symbol is defined twice (above): two functions or globals have one name" >&2
  rc=1
fi
# what the scorer reads (ext/tools/progress.py): the inputs of the link
# with repository paths, relative to the image's directory
if [ $rc -eq 0 ]; then
  { sed 's|^|../df4oed/|' "$OUT/order.txt"; echo "stubs.obj"; } > "$OUT/df4oed.exe.rsp"
  echo "oedlink.sh: $OUT/df4oed.exe ($(wc -l < "$OUT/stubs.txt") stubs)"
fi
exit $rc
