#!/usr/bin/env bash
# build/linux/check.sh -- are the tools of the Linux build here? Each one is
# tried (a 32-bit compile and link, not only its name); what is missing is
# listed with the packages of Debian/Ubuntu, Fedora and Arch.
#
#   build/linux/check.sh          the game's build
#   build/linux/check.sh --dxvk   also DXVK's (meson, ninja, glslang)
#
# build/linux/build.sh runs it first.
set -uo pipefail
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
missing=()
need() { missing+=("$1|$2|$3|$4"); }   # what | Debian/Ubuntu | Fedora | Arch

command -v clang > /dev/null && command -v clang++ > /dev/null \
  || need "clang" "clang" "clang" "clang"
command -v ld.lld > /dev/null || need "the LLVM linker (ld.lld)" "lld" "lld" "lld"
command -v python3 > /dev/null || need "python3" "python3" "python3" "python"
command -v pkg-config > /dev/null || need "pkg-config" "pkg-config" "pkgconf-pkg-config" "pkgconf"

if command -v clang > /dev/null; then
  printf '#include <stdio.h>\n#include <stdlib.h>\nint main(void) { return 0; }\n' > "$T/a.c"
  clang -m32 -c "$T/a.c" -o "$T/a.o" 2> "$T/c.log" \
    || need "32-bit C headers (clang -m32: $(head -1 "$T/c.log"))" "gcc-multilib" "glibc-devel.i686" "lib32-glibc"
  printf '#include <string>\n#include <vector>\nint main() { std::string s; return (int)s.size(); }\n' > "$T/b.cpp"
  clang++ -m32 -c "$T/b.cpp" -o "$T/b.o" 2> "$T/cxx.log" \
    || need "32-bit C++ headers (clang++ -m32: $(head -1 "$T/cxx.log"))" "g++-multilib" "libstdc++-devel.i686" "lib32-gcc-libs"
  if [ -f "$T/b.o" ] && command -v ld.lld > /dev/null; then
    clang++ -m32 -fuse-ld=lld "$T/b.o" -o "$T/b" 2> "$T/ld.log" \
      || need "32-bit C++ libraries to link (clang++ -m32: $(grep -m1 -i error "$T/ld.log"))" \
              "g++-multilib" "libstdc++-devel.i686 glibc-devel.i686" "lib32-gcc-libs"
  fi
fi

# SDL2: its headers (any width) and its 32-bit library
if ! pkg-config --exists sdl2 2> /dev/null && [ ! -f /usr/include/SDL2/SDL.h ]; then
  need "SDL2's headers" "libsdl2-dev" "SDL2-devel" "sdl2"
fi
sdl32=""
for l in /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 /usr/lib32/libSDL2-2.0.so.0 /usr/lib/libSDL2-2.0.so.0; do
  [ -f "$l" ] && file -L "$l" 2> /dev/null | grep -q "32-bit" && { sdl32=$l; break; }
done
[ -n "$sdl32" ] || need "SDL2's 32-bit library" "libsdl2-2.0-0:i386" "SDL2.i686" "lib32-sdl2"

if [ "${1:-}" = --dxvk ]; then
  command -v meson > /dev/null || need "meson" "meson" "meson" "meson"
  command -v ninja > /dev/null || need "ninja" "ninja-build" "ninja-build" "ninja"
  command -v glslangValidator > /dev/null || command -v glslang > /dev/null \
    || need "glslang" "glslang-tools" "glslang" "glslang"
  command -v git > /dev/null || need "git" "git" "git" "git"
fi

[ ${#missing[@]} -eq 0 ] && exit 0
echo "check.sh: the build needs these, which are not here:" >&2
deb=(); fed=(); arch=()
for m in "${missing[@]}"; do
  IFS='|' read -r what d f a <<< "$m"
  echo "  - $what" >&2
  deb+=($d); fed+=($f); arch+=($a)
done
uniq_words() { printf '%s\n' "$@" | awk '!seen[$0]++' | tr '\n' ' '; }
echo >&2
echo "  Debian/Ubuntu: sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install $(uniq_words "${deb[@]}")" >&2
echo "  Fedora:        sudo dnf install $(uniq_words "${fed[@]}")" >&2
echo "  Arch:          sudo pacman -S $(uniq_words "${arch[@]}")   (multilib enabled in /etc/pacman.conf)" >&2
exit 1
