#!/usr/bin/env bash
# tests/loaders/run.sh -- the loaders of retail's 32-bit file layouts
# (test_loaders.c), at 32 and at 64 bits.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
source "$ROOT/build/linux/deps.sh"
dfsrc_need_dxvk headers
DXVK=ext/dxvk/include/native
OUT=out/tests/loaders
mkdir -p "$OUT"
rc=0
for arch in x86 x86_64; do
  DFSRC_ARCH=$arch
  source build/linux/flags.sh
  objs=()
  for f in src/dfbhd/textmgr.c src/dfbhd/sndbank.c tests/loaders/test_loaders.c; do
    o=$OUT/$(basename "${f%.c}")-$arch.o
    clang -x c "${FLAGS[@]}" -I src/dfbhd -c "$f" -o "$o"
    objs+=("$o")
  done
  # (sndbank.c's other names: not called here)
  clang --target=$ARCH_TARGET $ARCH_M -no-pie "${objs[@]}" -Wl,--unresolved-symbols=ignore-all -o "$OUT/test_loaders-$arch"
  echo "== $arch"
  "$OUT/test_loaders-$arch" || rc=1
done
exit $rc
