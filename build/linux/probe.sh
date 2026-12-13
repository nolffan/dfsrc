#!/usr/bin/env bash
# build/linux/probe.sh -- how far the game is from compiling for Linux.
#
# Compiles each C and C++ file of dfbhd.dsp for 32-bit Linux (ELF, i686)
# (or its replacement on Linux: build/linux/replaced.txt),
# with the Win32 headers of src/platform/linux/include/ and DXVK Native's
# (ext/dxvk), and links nothing. It prints how many files compile, the
# headers that are missing, and the names that no header declares yet,
# most used first: the list of the work of step 2 (docs/PORTING.md).
#
#   build/linux/probe.sh [N]     (N: how many names to print; default 40)
#
# Needs clang and the 32-bit C and C++ libraries' headers (Debian/Ubuntu:
# g++-multilib), and the submodule ext/dxvk with its DirectX headers:
#   git submodule update --init ext/dxvk
#   git -C ext/dxvk submodule update --init --depth 1 include/native/directx
set -uo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
OUT=$ROOT/out/linux-probe
SRC=src/dfbhd
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
rm -rf "$OUT"; mkdir -p "$OUT/log"

# MS extensions (__int64, __declspec, ...) and the inline assembly of MSVC
# (-fasm-blocks): still 32-bit x86. -O2 as the real build: at -O0 clang
# has too few registers for some of the inline assembly (models.cpp). -fpermissive: errors of old C++ that
# GCC and clang accept with it.
FLAGS=(--target=i686-linux-gnu -m32 -fno-pic -O2 -fms-extensions -fasm-blocks -fdelayed-template-parsing
  -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -Wno-everything
  -D DFSRC_MODERN -D DFSRC_CLANG -D DFSRC_LINUX -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/d3dx8 -I "$DXVK/windows" -I "$DXVK/directx" -I src/dfsrc)

# the sources: dfbhd.dsp's, with the replacements of build/linux/replaced.txt
grep -v '^#' build/linux/replaced.txt | awk 'NF == 2' > "$OUT/replaced.txt"
tr -d '\r' < $SRC/dfbhd.dsp | sed -n 's/^SOURCE=\.\\//p' | grep -iE '\.(c|cpp)$' \
  | while read -r f; do
      r=$(awk -v f="$f" '$1 == f { print $2 }' "$OUT/replaced.txt")
      if [ -n "$r" ]; then echo "$r"; else echo "$SRC/$f"; fi
    done > "$OUT/sources.txt"
xargs -P"$(nproc)" -I{} bash -c '
  f={}; b=$(basename "$f"); case "$f" in *.c) lang=c ;; *) lang=c++ ;; esac
  if clang++ -x $lang "${@}" -I src/dfbhd -ferror-limit=0 -c "$f" -o /dev/null > "'"$OUT"'/log/$b.log" 2>&1
  then echo "$f" >> "'"$OUT"'/ok.txt"; fi' _ "${FLAGS[@]}" < "$OUT/sources.txt"
touch "$OUT/ok.txt"

n=$(wc -l < "$OUT/sources.txt"); ok=$(wc -l < "$OUT/ok.txt")
cat "$OUT"/log/*.log > "$OUT/all.log"
echo "files that compile: $ok / $n; errors: $(grep -c 'error:' "$OUT/all.log")"
echo
echo "missing headers:"
grep -oE "'[^']+' file not found" "$OUT/all.log" | sort | uniq -c | sort -rn | sed 's/^/  /'
echo
echo "names that no header declares (uses):"
grep -oE "(undeclared identifier|unknown type name) '[^']+'" "$OUT/all.log" \
  | sed -E "s/.*'([^']+)'/\1/" | sort | uniq -c | sort -rn | head -"${1:-40}" \
  | awk '{printf "  %s (%s)\n", $2, $1}'
echo
echo "per file: $OUT/log/; all: $OUT/all.log"
