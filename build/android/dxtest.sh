#!/bin/bash
# Builds out/android/dxtest-<abi>.apk: Direct3D 8 through DXVK, shown by
# OpenXR (src/android/xr) on the Quest. Default ABI: armeabi-v7a.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
export DFSRC_ABIS=${DFSRC_ABIS:-armeabi-v7a}
. "$HERE/env.sh"
bash "$HERE/openxr.sh"
bash "$HERE/dxvk.sh"           # SDL2 first, inside
OUT=$ROOT/out/android
SRC=$ROOT/src/android
DX=$ROOT/ext/dxvk
KS=$OUT/debug.keystore
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storepass android -keypass android \
    -alias dfsrc -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=dfsrc debug" >/dev/null 2>&1

# Java: SDL's activity and ours, to one classes.dex
J=$OUT/dxtest-java; rm -rf "$J"; mkdir -p "$J/classes"
# (android.jar on the class path, not the boot class path: Java 8 lambdas
# need the JDK's own java.lang.invoke; d8 then desugars them)
javac -nowarn -source 8 -target 8 -classpath "$ANDROID_JAR" -d "$J/classes" \
    $(find "$ROOT/ext/sdl2/android-project/app/src/main/java" "$SRC/dxtest/java" -name '*.java') \
    >"$J/javac.log" 2>&1 || { grep -v "^warning\|^Note:" "$J/javac.log"; exit 1; }
"$BUILD_TOOLS/d8" --min-api $ANDROID_API --lib "$ANDROID_JAR" --output "$J" \
    $(find "$J/classes" -name '*.class')

for abi in $DFSRC_ABIS; do
    w=$OUT/dxtest-$abi; rm -rf "$w"; mkdir -p "$w/lib/$abi"
    sdl=$OUT/sdl2/$abi; xr=$OUT/openxr/$abi; dxvk=$OUT/dxvk/$abi
    "$NDK_BIN/clang++" --target=$(abi_triple $abi) -O2 -g -Wall -Wno-unused-function -fPIC \
        -shared -std=c++17 -static-libstdc++ \
        -I"$sdl/include/SDL2" -I"$xr/include" -I"$SRC/xr" \
        -I"$DX/include/native/windows" -I"$DX/include/native/directx" \
        "$SRC/dxtest/main.cpp" "$SRC/xr/dfxr.cpp" \
        -L"$sdl/lib" -L"$xr/lib" -L"$dxvk" \
        -lSDL2 -ldxvk_d3d8 -lopenxr_loader -lvulkan -landroid -llog \
        -Wl,-soname,libmain.so -o "$w/lib/$abi/libmain.so"
    cp "$sdl/lib/libSDL2.so" "$xr/lib/libopenxr_loader.so" "$dxvk"/libdxvk_d3d*.so "$w/lib/$abi/"
    "$NDK_BIN/llvm-strip" --strip-unneeded "$w"/lib/$abi/*.so
    "$BUILD_TOOLS/aapt2" link -o "$w/base.apk" -I "$ANDROID_JAR" \
        --manifest "$SRC/dxtest/AndroidManifest.xml"
    cp "$J/classes.dex" "$w/"
    (cd "$w" && zip -q base.apk classes.dex && zip -q -0 -r base.apk lib)
    "$BUILD_TOOLS/zipalign" -f -p 4 "$w/base.apk" "$w/aligned.apk"
    "$BUILD_TOOLS/apksigner" sign --ks "$KS" --ks-pass pass:android \
        --out "$OUT/dxtest-$abi.apk" "$w/aligned.apk"
    echo "dxtest: $OUT/dxtest-$abi.apk"
done
