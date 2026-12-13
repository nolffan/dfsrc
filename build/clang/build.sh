#!/usr/bin/env bash
# build/clang/build.sh -- the game (dfbhd.exe, the modern build) with a
# modern toolchain: clang-cl and lld-link (LLVM), run natively on Linux, in
# place of Visual C++ 6 under Wine. The target is still 32-bit Windows
# (i686-pc-windows-msvc): the code still calls Win32 and DirectX 8, and the
# game still runs under Wine. This is step 1 of README.md's direction.
#
#   build/clang/build.sh [compile|link|all]     (default: all)
#
# Needs clang, clang-cl, lld-link, llvm-rc (or llvm-rc-<N>) and the
# submodule ext/toolchains (the VC6 SP5 headers and libraries and the
# DirectX 8.1 SDK). Output: out/clang/dfbhd.exe; objects in out/clang/obj/,
# a log of each compile in out/clang/log/.
set -uo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
TC=$ROOT/ext/toolchains
VC=$TC/msvc-6.00-8966
DX=$TC/dxsdk-8.1
OUT=$ROOT/out/clang
SRC=src/dfbhd
mkdir -p "$OUT/obj" "$OUT/log"

find_tool() { for t in "$@"; do command -v "$t" >/dev/null && { echo "$t"; return; }; done; echo "missing: $1" >&2; exit 1; }
CLANGCL=$(find_tool clang-cl clang-cl-18 clang-cl-19 clang-cl-17)
LLD=$(find_tool lld-link lld-link-18 lld-link-19 lld-link-17)

# The flags of dfbhd.dsp's Release configuration, with /D DFSRC_MODERN.
# -fms-compatibility-version=12: the dialect of cl 12.00 (VC6).
# No C++ exceptions (/GX of the project): clang's tables need
# __CxxFrameHandler3, which libcmt.lib of VC6 does not have. The game has
# one try/catch (aitask.cpp), which catches an access violation: with
# DFSRC_CLANG it is __try/__except. No /GS: VC6 has no security cookie.
# The warnings that old code gives by the thousand are off; real errors stay.
# The code is decompiled to do what the retail machine code does, which
# cl 12.00 compiled without the optimizations that assume no undefined
# behaviour: signed overflow wraps (-fwrapv), pointers of any type alias
# (-fno-strict-aliasing), and a test of a null pointer, or of a null
# "this" (score.cpp), stays (-fno-delete-null-pointer-checks).
#
# The warnings: only those that can show a bug (docs/CLANG.md). Every
# warning: WARN=-Weverything build/clang/build.sh (about 97,000).
if [ -n "${WARN:-}" ]; then read -ra WARN <<< "$WARN"; else
WARN=(-Wuninitialized -Wsometimes-uninitialized -Waddress-of-temporary
  -Wtautological-compare -Warray-bounds -Wreturn-type
  -Wundefined-bool-conversion -Wsizeof-array-argument -Wsizeof-pointer-memaccess
  -Wunsequenced -Wdangling -Wreturn-stack-address)
fi
CFLAGS=(--target=i686-pc-windows-msvc -fms-compatibility-version=12.00 -fms-extensions
  /nologo /MT /O2 /GS- /EHs-c- /Zc:wchar_t- /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /D DFSRC_MODERN /D DFSRC_CLANG
  -imsvc "$OUT/include" -imsvc "$DX/include" -imsvc "$VC/INCLUDE" -I src/dfsrc
  -fdelayed-template-parsing
  -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks
  -Wno-everything ${WARN[@]})
# the sources of dfbhd.dsp; the modern build has no assembly mixer
sources() { tr -d '\r' < $SRC/dfbhd.dsp | sed -n 's/^SOURCE=\.\\//p' | grep -iE '\.(c|cpp)$'; }

compile() {
  bash "$(dirname "$0")/stlfix.sh" > /dev/null
  local n=0 fail=0 f
  sources > "$OUT/sources.txt"
  for f in $(cat "$OUT/sources.txt"); do
    local o=$OUT/obj/${f%.*}.obj
    if [ "$o" -nt "$SRC/$f" ] && [ -z "${FORCE:-}" ]; then continue; fi
    echo "$f"
  done | xargs -r -P"$(nproc)" -I{} bash -c '
      f={}; o="'"$OUT"'/obj/${f%.*}.obj"
      if "$0" "${@}" /c "'"$SRC"'/$f" /Fo"$o" > "'"$OUT"'/log/$f.log" 2>&1; then :; else echo "FAIL $f"; fi' \
      "$CLANGCL" "${CFLAGS[@]}"
  "$CLANGCL" "${CFLAGS[@]}" /c build/clang/shim.cpp /Fo"$OUT/shim.obj" > "$OUT/log/shim.cpp.log" 2>&1 \
    || { cat "$OUT/log/shim.cpp.log"; return 1; }
  n=$(wc -l < "$OUT/sources.txt")
  fail=$(for f in $(cat "$OUT/sources.txt"); do [ -f "$OUT/obj/${f%.*}.obj" ] || echo x; done | wc -l)
  echo "compile: $((n-fail)) / $n objects, $(cat "$OUT"/log/*.log | grep -c 'warning:') warning(s) (out/clang/log/)"
  [ "$fail" = 0 ]
}

case "${1:-all}" in
  compile) compile ;;
  link) bash "$(dirname "$0")/link.sh" ;;
  all) compile && bash "$(dirname "$0")/link.sh" ;;
  *) echo "usage: $0 [compile|link|all]" >&2; exit 2 ;;
esac
