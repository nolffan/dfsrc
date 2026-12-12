#!/usr/bin/env bash
# Link the mission editor: dfbhdmed.exe from the objects of src/dfbhdmed/
# (as dfbhdmed.dsp compiles them), with stubs for what is not written yet.
#
#   build/medlink.sh       (inside the build container; `make link`)
#
# The output is in src/built/Release/dfbhdmed-link/: dfbhdmed.exe,
# dfbhdmed.map, link.log, stubs.txt (the symbols that have a stub), and
# dfbhdmed.exe.rsp (the inputs of the link, for the scorer).
# progress/targets.py scores dfbhdmed.exe from this link and its map;
# stubs.obj is not scored (third_party).
#
# The steps are those of build/link.sh (the game):
#
# 1. The resources (src/dfbhdmed/dfbhdmed.rc), and the aliases
#    (src/dfbhdmed/aliases.txt).
# 2. A first link with /FORCE:UNRESOLVED gives the symbols that nothing
#    defines; build/mkstubs.py makes stubs.obj of them (--layout: the
#    globals named for their retail address at their retail distances).
# 3. The link with the stubs. A symbol defined twice is an error.
#
# The link is /OPT:REF, as the retail link: the editor links only some
# functions of the game's files (GLib2, the C library). The /INCLUDE:s of
# build/mkincludes.py keep the functions of src/dfbhdmed/ that have an
# address of the editor (0x401000..0x490a30), also when nothing calls
# them yet.
#
# The order of the objects is the order of the retail image: the editor's
# own files (0x401000..), GLib2 (0x482750..), the JPEG library, the path
# and text loaders and the C library of the game (0x48f200..).
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$REPO"
OBJ=src/built/Release/dfbhdmed
OUT=src/built/Release/dfbhdmed-link
mkdir -p "$OUT"
[ -f "$OBJ/dfbhdmed.lib.rsp" ] || { echo "medlink.sh: build dfbhdmed first (make)" >&2; exit 1; }

# the objects of the library (dfbhdmed.dsp's order), the editor's own
# files first, then those of GLib2 and of the C library (the game's files
# from ..\dfbhd\ and the editor's copies of them)
tr -d '\r' < "$OBJ/dfbhdmed.lib.rsp" | grep -i '\.obj$' | sed 's|.*\\||' > "$OUT/all.txt"
GLIB="glib gsnap gversion gimage gfont gsysinfo gdevice gpermute gtarget gtexture gobject folded"
CLIB="jpeglib pathpart textload textmgr memmgr file pff"
{
  while read -r o; do
    case " $GLIB $CLIB " in *" ${o%.obj} "*) ;; *) echo "$o" ;; esac
  done < "$OUT/all.txt"
  for b in $GLIB $CLIB; do echo "$b.obj"; done
} > "$OUT/order.txt"
[ "$(sort -u "$OUT/order.txt" | wc -l)" = "$(wc -l < "$OUT/all.txt")" ] \
  || { echo "medlink.sh: the order of the objects lost or added a file" >&2; exit 1; }
while read -r o; do echo "$(dfsrc_wpath "$REPO/$OBJ/$o")"; done < "$OUT/order.txt" > "$OUT/objs.rsp"

# 1. the resources
run_rc /l 0x409 /d NDEBUG /i "$(dfsrc_wpath "$REPO/src/dfbhdmed")" \
  /fo"$(dfsrc_wpath "$REPO/$OUT/dfbhdmed.res")" \
  "$(dfsrc_wpath "$REPO/src/dfbhdmed/dfbhdmed.rc")" > "$OUT/rc.log" 2>&1 \
  || { cat "$OUT/rc.log"; exit 1; }

LIBS="kernel32.lib user32.lib gdi32.lib advapi32.lib comdlg32.lib comctl32.lib
      d3d8.lib d3dx8.lib"
FLAGS="/nologo /SUBSYSTEM:WINDOWS /MACHINE:IX86 /OPT:REF"

# the functions that nothing calls yet stay in the image (build/mkincludes.py)
python3 build/mkincludes.py "$OBJ" src/dfbhdmed "$OUT/includes.rsp" 401000 490a30
FLAGS="$FLAGS @$(dfsrc_wpath "$REPO/$OUT/includes.rsp")"

# the names that the editor's files give to functions of other names
# (src/dfbhdmed/aliases.txt): weak externals
python3 ext/tools/mkaliasobj.py src/dfbhdmed/aliases.txt "$OUT/aliases.obj" > "$OUT/aliases.log"

# 2. what nothing defines
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/pass1.exe")" /FORCE:UNRESOLVED \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" "$(dfsrc_wpath "$REPO/$OUT/aliases.obj")" $LIBS > "$OUT/pass1.log" 2>&1 || true
tr -d '\r' < "$OUT/pass1.log" | grep 'unresolved external symbol' \
  | sed -E 's/.*unresolved external symbol ([^ ]+)$/\1/; s/.*\((\?[^()]+)\)$/\1/' \
  | sort -u > "$OUT/stubs.txt"
rm -f "$OUT/pass1.exe"
python3 build/mkstubs.py --layout "$OUT/stubs.txt" "$OUT/stubs.obj"

# 3. the link
rc=0
run_link $FLAGS /OUT:"$(dfsrc_wpath "$REPO/$OUT/dfbhdmed.exe")" /MAP:"$(dfsrc_wpath "$REPO/$OUT/dfbhdmed.map")" \
  @"$(dfsrc_wpath "$REPO/$OUT/objs.rsp")" "$(dfsrc_wpath "$REPO/$OUT/stubs.obj")" \
  "$(dfsrc_wpath "$REPO/$OUT/aliases.obj")" "$(dfsrc_wpath "$REPO/$OUT/dfbhdmed.res")" $LIBS \
  > "$OUT/link.log" 2>&1 || rc=$?
tr -d '\r' < "$OUT/link.log" | grep -v '^$' || true
if tr -d '\r' < "$OUT/link.log" | grep -qE 'LNK4006|LNK2005'; then
  echo "medlink.sh: a symbol is defined twice (above): two functions or globals have one name" >&2
  rc=1
fi
# what the scorer reads (ext/tools/progress.py): the inputs of the link
# with repository paths, relative to the image's directory
if [ $rc -eq 0 ]; then
  { sed 's|^|../dfbhdmed/|' "$OUT/order.txt"; echo "stubs.obj"; echo "aliases.obj"; } > "$OUT/dfbhdmed.exe.rsp"
  echo "medlink.sh: $OUT/dfbhdmed.exe ($(wc -l < "$OUT/stubs.txt") stubs)"
fi
exit $rc
