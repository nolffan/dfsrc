#!/usr/bin/env bash
# build/linux/samecode.sh DIR -- compiles each file of the game for 32-bit
# Linux into DIR (without debug data), then, with a second DIR, tells
# which objects have other code or data:
#   build/linux/samecode.sh out/code-before
#   ... (a change that must not change the 32-bit code)
#   build/linux/samecode.sh out/code-after out/code-before
set -uo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
source build/linux/flags.sh
F=(); for f in "${FLAGS[@]}"; do case "$f" in -gline-tables-only|-gdwarf-4) ;; *) F+=("$f") ;; esac; done
SDLF=$(pkg-config --cflags sdl2)
OUT=$1
mkdir -p "$OUT"
tr -d '\r' < src/dfbhd/dfbhd.dsp | sed -n 's/^SOURCE=\.\\//p' | grep -iE '\.(c|cpp)$' | grep -v '^dplay.cpp$' \
  | xargs -P"$(nproc)" -I{} bash -c 'f={}; case $f in *.c) l=c;; *) l=c++;; esac
      clang++ -x $l "$@" -g0 -I src/dfbhd -c src/dfbhd/$f -o '"$OUT"'/$f.o 2> '"$OUT"'/$f.err || echo "does not compile: $f"' _ "${F[@]}" $SDLF
[ $# -ge 2 ] || exit 0
diff=0
for o in "$OUT"/*.o; do
  b=$2/$(basename "$o")
  for sec in .text .data .rodata .bss; do
    if ! cmp -s <(objcopy -O binary --only-section="$sec" "$o" /dev/stdout 2>/dev/null) \
                <(objcopy -O binary --only-section="$sec" "$b" /dev/stdout 2>/dev/null); then
      echo "other $sec: $(basename "$o")"; diff=1
    fi
  done
  if ! cmp -s <(nm "$o" | awk '{print $NF}' | sort) <(nm "$b" | awk '{print $NF}' | sort); then
    echo "other names: $(basename "$o")"; diff=1
  fi
done
[ $diff = 0 ] && echo "samecode: the same code, data and names in each object"
exit $diff
