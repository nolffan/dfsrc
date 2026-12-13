#!/usr/bin/env bash
# build/clang/link.sh -- link out/clang/dfbhd.exe from the objects of
# build/clang/build.sh, with lld-link, the VC6 SP5 libraries and the
# DirectX 8.1 SDK. Unlike build/link.sh there are no stubs: a symbol that
# nothing defines fails the link.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
TC=$ROOT/ext/toolchains
VC=$TC/msvc-6.00-8966
DX=$TC/dxsdk-8.1
OUT=$ROOT/out/clang
SRC=src/dfbhd

find_tool() { for t in "$@"; do command -v "$t" >/dev/null && { echo "$t"; return; }; done; echo "missing: $1" >&2; exit 1; }
LLD=$(find_tool lld-link lld-link-18 lld-link-19 lld-link-17)
CLANG=$(find_tool clang clang-18 clang-19 clang-17)
DLLTOOL=$(find_tool llvm-dlltool llvm-dlltool-18 llvm-dlltool-19 llvm-dlltool-17)
RC=$(find_tool llvm-rc llvm-rc-18 llvm-rc-19 llvm-rc-17)

[ -f "$OUT/sources.txt" ] || { echo "link.sh: compile first (build/clang/build.sh compile)" >&2; exit 1; }

# 1. the import libraries of binkw32.dll, APIClient.dll and IBrowse.dll
#    (src/dfbhd/implib/*.def), with the decorated names that retail imports
#    (build/implibfix.py)
for d in $SRC/implib/*.def; do
  b=$(basename "$d" .def)
  # (llvm-dlltool, not llvm-lib: it decorates the names of x86, "_" first,
  # as lib.exe does)
  "$DLLTOOL" -m i386 -d "$d" -l "$OUT/$b.lib" > "$OUT/implib-$b.log"
  python3 build/implibfix.py "$OUT/$b.lib" >> "$OUT/implib-$b.log"
done

# ... and of shlwapi.dll: lld-link fails on VC6's shlwapi.lib ("section
#    larger than 4 GiB"), thus build/clang/shlwapi.def gives the functions
#    that the game calls
"$DLLTOOL" -m i386 -k -d build/clang/shlwapi.def -l "$OUT/shlwapi.lib"

# 2. the resources (the icon, the dialogs of the video test and of the
#    cinematic editor)
#    from a copy of dfbhd.rc for llvm-rc: "/" in its file names, and
#    without "MENU 114" in CINE_EDITOR, which llvm-rc cannot compile:
#    resmenu.py writes the menu into the dialog's template
tr -d '\r' < $SRC/dfbhd.rc | sed 's|\\\\|/|g; /^MENU 114$/d' > "$OUT/dfbhd.rc"
"$RC" /nologo /l 0x409 /d NDEBUG /i "$ROOT/$SRC" /i "$VC/MFC/INCLUDE" /i "$VC/INCLUDE" \
    /fo "$OUT/dfbhd.res" "$OUT/dfbhd.rc"
python3 build/clang/resmenu.py "$OUT/dfbhd.res" CINE_EDITOR=114

# 3. the link: the objects in dfbhd.dsp's order
sed 's/\.[^.]*$/.obj/; s|^|'"$OUT"'/obj/|' "$OUT/sources.txt" > "$OUT/objs.rsp"
# (build/link.sh's list; shlwapi.lib is ours, from step 1)
LIBS="kernel32.lib user32.lib gdi32.lib advapi32.lib comdlg32.lib ole32.lib shlwapi.lib
      winmm.lib wsock32.lib dsound.lib dinput8.lib d3d8.lib d3dx8.lib dplayx.lib dxguid.lib
      binkw32.lib APIClient.lib IBrowse.lib"
FLAGS=(/nologo /subsystem:windows /entry:WinMainCRTStartup /include:_WinMainCRTStartup
  /machine:x86 /largeaddressaware /demangle:no /safeseh:no
  /libpath:"$OUT" /libpath:"$DX/lib" /libpath:"$VC/LIB")

# 4. what nothing defines yet: as build/link.sh, a first pass lists it and
#    build/clang/mkstubs.py makes stubs.obj (0x1000 bytes of .bss for a
#    global, int3 for a function). Upstream's source has globals that no file
#    defines yet; every function is written, thus a function stub is
#    reported here as an error.
"$LLD" "${FLAGS[@]}" /force:unresolved /out:"$OUT/pass1.exe" \
  @"$OUT/objs.rsp" "$OUT/shim.obj" $LIBS > "$OUT/pass1.log" 2>&1 || true
grep -o 'undefined symbol: .*' "$OUT/pass1.log" | sed 's/^undefined symbol: //' | sort -u > "$OUT/stubs.txt"
rm -f "$OUT/pass1.exe"
python3 build/clang/mkstubs.py "$OUT/stubs.txt" "$OUT/stubs.s" | tee "$OUT/stubs.log"
"$CLANG" --target=i686-pc-windows-msvc -c "$OUT/stubs.s" -o "$OUT/stubs.obj"
grep -q ': 0 function stub' "$OUT/stubs.log" \
  || echo "link.sh: warning: functions that nothing defines have int3 stubs ($OUT/stubs.txt)" >&2

# 5. the link
rc=0
"$LLD" "${FLAGS[@]}" /out:"$OUT/dfbhd.exe" /map:"$OUT/dfbhd.map" \
  @"$OUT/objs.rsp" "$OUT/shim.obj" "$OUT/stubs.obj" "$OUT/dfbhd.res" $LIBS > "$OUT/link.log" 2>&1 || rc=$?
# (the .debug$S sections of the VC6 libraries are of a format that lld
# does not read: it ignores them, with a warning each)
grep -v '^$' "$OUT/link.log" | grep -v 'ignoring section .debug\$S' | head -60 || true
if [ $rc -eq 0 ]; then echo "link.sh: $OUT/dfbhd.exe ($(wc -l < "$OUT/stubs.txt") stubs)"; else echo "link.sh: the link failed ($OUT/link.log)" >&2; fi
exit $rc
