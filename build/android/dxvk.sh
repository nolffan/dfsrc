#!/bin/bash
# Builds DXVK's d3d8 and d3d9 (ext/dxvk, zlib licence) for each ABI into
# out/android/dxvk/<abi>/: libdxvk_d3d8.so and libdxvk_d3d9.so, with SDL2 as
# the window system (build/android/sdl2.sh first).
#
# build/android/patches/dxvk-android.patch is applied to ext/dxvk first
# (once; it is kept as a patch, not committed in the submodule):
#   - VK_EXT_load_store_op_none stands in for the KHR extension (Quest 3);
#   - VK_KHR_maintenance6 is optional (Quest 3 lacks it; one copy path
#     falls back without it);
#   - SDL2 is libSDL2.so on Android; the libraries have no versioned names;
#   - natively, $DXVK_OPENXR_LIBRARY names a library exporting
#     __wineopenxr_GetVulkan{Instance,Device}Extensions, so DXVK's devices
#     carry what the OpenXR runtime needs;
#   - d3d8 objects hand out d3d9's Vulkan interop interfaces;
#   - the OpenXR provider is registered natively too (it was Windows-only).
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
. "$HERE/env.sh"
. "$ROOT/build/linux/deps.sh"
dfsrc_need_dxvk full
SRC=$ROOT/ext/dxvk
PATCH=$HERE/patches/dxvk-android.patch
if git -C "$SRC" apply --reverse --check "$PATCH" 2>/dev/null; then :
else git -C "$SRC" apply "$PATCH"; echo "dxvk: patch applied"; fi
bash "$HERE/sdl2.sh"

for abi in $DFSRC_ABIS; do
    out=$ROOT/out/android/dxvk/$abi
    b=$ROOT/out/android/dxvk-build/$abi
    case $abi in
    armeabi-v7a) fam=arm; cpu=armv7a ;;
    arm64-v8a)   fam=aarch64; cpu=armv8a ;;
    esac
    sdl=$ROOT/out/android/sdl2/$abi
    tri=$(abi_triple $abi)
    mkdir -p "$b"
    cat >"$b.cross" <<EOF
[binaries]
c = '$NDK_BIN/clang'
cpp = '$NDK_BIN/clang++'
ar = '$NDK_BIN/llvm-ar'
strip = '$NDK_BIN/llvm-strip'
pkg-config = 'pkg-config'

[built-in options]
c_args = ['--target=$tri', '-fPIC']
cpp_args = ['--target=$tri', '-fPIC']
c_link_args = ['--target=$tri', '-static-libstdc++']
cpp_link_args = ['--target=$tri', '-static-libstdc++']

[properties]
pkg_config_libdir = '$sdl/lib/pkgconfig'
sys_root = '$sdl'

[host_machine]
system = 'android'
cpu_family = '$fam'
cpu = '$cpu'
endian = 'little'
EOF
    if [ ! -f "$b/build.ninja" ]; then
        (cd "$SRC" && PKG_CONFIG_LIBDIR=$sdl/lib/pkgconfig PKG_CONFIG_SYSROOT_DIR= \
            meson setup --cross-file "$b.cross" --buildtype release --strip \
            --force-fallback-for=libdisplay-info \
            -Denable_d3d10=false -Denable_d3d11=false -Denable_dxgi=false \
            -Dnative_sdl2=enabled -Dnative_sdl3=disabled -Dnative_glfw=disabled \
            -Dnative_xcb=disabled -Dnative_wayland=disabled "$b") >"$b.log" 2>&1 ||
            { tail -30 "$b.log"; exit 1; }
    fi
    ninja -C "$b" >"$b.ninja.log" 2>&1 || { grep -E "error|FAILED" "$b.ninja.log" | head -30; exit 1; }
    mkdir -p "$out"
    for l in d3d8 d3d9; do
        cp "$(find "$b" -name "libdxvk_$l.so" | head -1)" "$out/"
    done
    echo "dxvk: $abi done"
done
