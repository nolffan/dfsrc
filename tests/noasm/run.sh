#!/usr/bin/env bash
# tests/noasm/run.sh -- the C versions of the game's inline assembly
# (DFSRC_NOASM) against the assembly itself, on 32-bit x86.
#
# Each test, tests/noasm/test_<name>.cpp, names in its first lines
#   // noasm-file: src/dfbhd/<file>
#   // noasm-names: <function or inline helper> ...
# The game's file is compiled twice: as the game is (the assembly), and
# with -DDFSRC_NOASM, its listed names made noasm_<name> (-D), its other
# definitions weak (objcopy), so the two share the game's data and the
# test can call both. Names of the game that the file uses and nothing
# here defines stay unresolved (0): the tests call only what they need,
# and the files' static constructors are left out.
#
#   tests/noasm/run.sh [name ...]    (default: all)
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
source "$ROOT/build/linux/deps.sh"
dfsrc_need_dxvk headers
DXVK=ext/dxvk/include/native
source build/linux/flags.sh
# (the assembly as written, against its C version: without the realignment,
# which gives SoundVolume its C version)
f2=(); for f in "${FLAGS[@]}"; do case "$f" in -mstackrealign|-DDFSRC_STACKREALIGN) ;; *) f2+=("$f") ;; esac; done
FLAGS=("${f2[@]}")
OUT=out/tests/noasm
mkdir -p "$OUT"
names=("$@")
[ ${#names[@]} -gt 0 ] || names=($(ls tests/noasm/test_*.cpp | sed 's#.*/test_##; s#\.cpp$##'))
rc=0
for n in "${names[@]}"; do
  t=tests/noasm/test_$n.cpp
  file=$(sed -n 's#^// noasm-file: *##p' "$t")
  rename=$(sed -n 's#^// noasm-names: *##p' "$t")
  if [ -z "$file" ]; then   # (a test of the helpers alone: dfsrc_noasm.h)
    clang++ -x c++ "${FLAGS[@]}" -I src/dfbhd -I src/dfsrc -c "$t" -o "$OUT/test_$n.o"
    clang++ -m32 -no-pie "$OUT/test_$n.o" -lm -o "$OUT/test_$n"
    echo "== $n"
    "$OUT/test_$n" || rc=1
    continue
  fi
  case "$file" in *.c) lang=c ;; *) lang=c++ ;; esac
  defs=()
  for r in $rename; do defs+=("-D$r=noasm_$r"); done
  clang++ -x $lang "${FLAGS[@]}" -I src/dfbhd -c "$file" -o "$OUT/${n}_asm.o"
  clang++ -x $lang "${FLAGS[@]}" -DDFSRC_NOASM "${defs[@]}" -I src/dfbhd -c "$file" -o "$OUT/${n}_c.o"
  objcopy --weaken "$OUT/${n}_c.o"
  # (the game's static constructors would call what is not linked here)
  for o in "$OUT/${n}_asm.o" "$OUT/${n}_c.o"; do
    objcopy -R .init_array -R .rel.init_array -R .ctors -R .rel.ctors "$o"
  done
  clang++ -x c++ "${FLAGS[@]}" -I src/dfbhd -I src/dfsrc -c "$t" -o "$OUT/test_$n.o"
  clang++ -m32 -no-pie "$OUT/test_$n.o" "$OUT/${n}_asm.o" "$OUT/${n}_c.o" \
    -Wl,--warn-unresolved-symbols -lm -o "$OUT/test_$n" 2> "$OUT/link_$n.log" || { cat "$OUT/link_$n.log"; exit 1; }
  # (what the test itself calls must be there: not the game's other names)
  if grep -E "test_$n\.(o|cpp)" "$OUT/link_$n.log" | grep -q "undefined"; then
    grep -E "test_$n\.(o|cpp)" "$OUT/link_$n.log" | grep undefined; rc=1; continue
  fi
  echo "== $n ($file)"
  "$OUT/test_$n" || rc=1
done
exit $rc
