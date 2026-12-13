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
#   build/linux/probe.sh --link  then also links the objects with the
#                                platform's (src/platform/) and lists the
#                                functions and data that nothing defines
#
# Needs clang and the 32-bit C and C++ libraries' headers (Debian/Ubuntu:
# g++-multilib), and the submodule ext/dxvk with its DirectX headers:
#   git submodule update --init ext/dxvk
#   git -C ext/dxvk submodule update --init --depth 1 include/native/directx
set -uo pipefail
LINK=""; [ "${1:-}" = --link ] && { LINK=1; shift; }
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
OUT=$ROOT/out/linux-probe
SRC=src/dfbhd
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
rm -rf "$OUT"; mkdir -p "$OUT/log" "$OUT/obj"

# MS extensions (__int64, __declspec, ...) and the inline assembly of MSVC
# (-fasm-blocks): still 32-bit x86. -O2 as the real build: at -O0 clang
# has too few registers for some of the inline assembly (models.cpp). -fpermissive: errors of old C++ that
# GCC and clang accept with it.
FLAGS=(--target=i686-linux-gnu -m32 -fno-pic -O2 -fms-extensions -fasm-blocks -fdelayed-template-parsing
  -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -Wno-everything
  -Werror=implicit-function-declaration -Werror=implicit-int
  -D DFSRC_MODERN -D DFSRC_CLANG -D DFSRC_LINUX -D_GNU_SOURCE -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/d3dx8 -I "$DXVK/windows" -I "$DXVK/directx" -I src/dfsrc)

# the sources: dfbhd.dsp's, with the replacements of build/linux/replaced.txt
grep -v '^#' build/linux/replaced.txt | awk 'NF == 2' > "$OUT/replaced.txt"
# SDL2's headers (the platform's user32 and gdi32). The 32-bit build takes
# the headers of the machine's own SDL2 when no 32-bit ones are installed
# (its SDL_config.h follows the pointer size); the library is the 32-bit one.
SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2 -D_REENTRANT")
for d in /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu; do
  [ -f "$d/SDL2/_real_SDL_config.h" ] && SDL_CFLAGS="$SDL_CFLAGS -idirafter $d"
done
SDL_LIB=""
for l in /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 /usr/lib32/libSDL2-2.0.so.0 /usr/lib/libSDL2-2.0.so.0; do
  [ -f "$l" ] && { SDL_LIB=$l; break; }
done

tr -d '\r' < $SRC/dfbhd.dsp | sed -n 's/^SOURCE=\.\\//p' | grep -iE '\.(c|cpp)$' \
  | while read -r f; do
      r=$(awk -v f="$f" '$1 == f { print $2 }' "$OUT/replaced.txt")
      if [ -n "$r" ]; then echo "$r"; else echo "$SRC/$f"; fi
    done > "$OUT/sources.txt"
xargs -P"$(nproc)" -I{} bash -c '
  f={}; b=$(basename "$f"); case "$f" in *.c) lang=c ;; *) lang=c++ ;; esac
  if clang++ -x $lang "${@}" -I src/dfbhd -ferror-limit=0 -c "$f" -o "'"$OUT"'/obj/$b.o" > "'"$OUT"'/log/$b.log" 2>&1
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

# --link: the platform's files (C and C++ of src/platform/linux and d3dx8,
# but the replacements, compiled above), then one link that reports every
# symbol that nothing defines
if [ -n "$LINK" ]; then
  { find src/platform/linux src/platform/d3dx8 -maxdepth 1 -name '*.c' -o -maxdepth 1 -name '*.cpp'
    echo src/CMPRSSH1/cmprssh1.c      # CMPRSSH1.DLL, built in (dlls.c)
  } | grep -vxFf <(awk '{print $2}' "$OUT/replaced.txt") > "$OUT/platform.txt" || true
  while read -r f; do
    b=$(basename "$f"); case "$f" in *.c) lang=c ;; *) lang=c++ ;; esac
    clang++ -x $lang "${FLAGS[@]}" $SDL_CFLAGS -I src/dfbhd -c "$f" -o "$OUT/obj/$b.o" > "$OUT/log/$b.log" 2>&1 \
      || { echo "platform: $f does not compile ($OUT/log/$b.log)"; }
  done < "$OUT/platform.txt"
  # the C library's file functions through w32_path (src/platform/linux/path.c)
  WRAP=(-Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove -Wl,--wrap=rename
        -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir)
  LDFLAGS=(-m32 -no-pie -fuse-ld=lld -Wl,--error-limit=0 -Wl,--disable-new-dtags,-rpath,'$ORIGIN' "${WRAP[@]}")
  # the globals that no file of upstream defines yet get space, as in the
  # Windows builds (build/clang/mkstubs.py); then the link again
  clang++ "${LDFLAGS[@]}" "$OUT"/obj/*.o $SDL_LIB -lm -lpthread -ldl -o "$OUT/dfbhd" > "$OUT/link1.log" 2>&1
  grep -oE "undefined symbol: .*" "$OUT/link1.log" | sed 's/undefined symbol: //' | sort -u \
    | grep '^g_' > "$OUT/datastubs.txt" || true
  python3 build/clang/mkstubs.py --elf "$OUT/datastubs.txt" "$OUT/datastubs.s" > /dev/null
  clang -m32 -c "$OUT/datastubs.s" -o "$OUT/datastubs.o"
  clang++ "${LDFLAGS[@]}" "$OUT"/obj/*.o "$OUT/datastubs.o" $SDL_LIB -lm -lpthread -ldl -o "$OUT/dfbhd" \
    > "$OUT/link.log" 2>&1
  grep -oE "undefined symbol: .*" "$OUT/link.log" | sed 's/undefined symbol: //' | sort -u > "$OUT/undefined.txt"
  echo
  echo "link: $(wc -l < "$OUT/datastubs.txt") globals that no file defines got space"
  echo
  echo "link: $(wc -l < "$OUT/undefined.txt") symbols that nothing defines ($OUT/undefined.txt)"
  head -"${1:-40}" "$OUT/undefined.txt" | sed 's/^/  /'
fi
