#!/bin/bash
# Builds SDL2 (ext/sdl2, release-2.32.10, zlib licence) for each ABI into
# out/android/sdl2/<abi>/: lib/libSDL2.so and include/SDL2. Its Java side
# (org.libsdl.app) is compiled into each APK by the APK scripts.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
. "$HERE/env.sh"
SRC=$ROOT/ext/sdl2
[ -f "$SRC/CMakeLists.txt" ] || git -C "$ROOT" submodule update --init ext/sdl2
for abi in $DFSRC_ABIS; do
    out=$ROOT/out/android/sdl2/$abi
    [ -f "$out/lib/libSDL2.so" ] && continue
    b=$ROOT/out/android/sdl2-build/$abi; mkdir -p "$(dirname "$b")"
    cmake -S "$SRC" -B "$b" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-$ANDROID_API \
        -DCMAKE_BUILD_TYPE=Release -DSDL_STATIC=OFF -DSDL_SHARED=ON -DSDL_TEST=OFF \
        -DCMAKE_INSTALL_PREFIX="$out" >"$b.log" 2>&1 || { tail -20 "$b.log"; exit 1; }
    cmake --build "$b" >>"$b.log" 2>&1 && cmake --install "$b" >>"$b.log" 2>&1 ||
        { tail -30 "$b.log"; exit 1; }
    echo "sdl2: $abi done"
done
