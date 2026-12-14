#!/bin/bash
# Builds the Khronos OpenXR loader (ext/openxr, Apache-2.0) for each ABI into
# out/android/openxr/<abi>/: libopenxr_loader.so and include/openxr.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
. "$HERE/env.sh"
SRC=$ROOT/ext/openxr
[ -f "$SRC/CMakeLists.txt" ] || git -C "$ROOT" submodule update --init ext/openxr

for abi in $DFSRC_ABIS; do
    out=$ROOT/out/android/openxr/$abi
    [ -f "$out/lib/libopenxr_loader.so" ] && continue
    b=$ROOT/out/android/openxr-build/$abi; mkdir -p "$(dirname "$b")"
    cmake -S "$SRC" -B "$b" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-$ANDROID_API \
        -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF -DBUILD_API_LAYERS=OFF \
        -DBUILD_CONFORMANCE_TESTS=OFF -DBUILD_ALL_EXTENSIONS=ON \
        -DDYNAMIC_LOADER=ON -DCMAKE_INSTALL_PREFIX="$out" >"$b.log" 2>&1 ||
        { tail -20 "$b.log"; exit 1; }
    cmake --build "$b" --target openxr_loader >>"$b.log" 2>&1 || { tail -30 "$b.log"; exit 1; }
    mkdir -p "$out/lib" "$out/include"
    cp "$(find "$b" -name libopenxr_loader.so | head -1)" "$out/lib/"
    cp -r "$SRC/include/openxr" "$out/include/"
    cp "$b"/include/openxr/*.h "$out/include/openxr/" 2>/dev/null || true
    echo "openxr: $abi done"
done
