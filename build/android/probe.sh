#!/bin/bash
# Builds the dfprobe APKs into out/android/: dfprobe-armeabi-v7a.apk and
# dfprobe-arm64-v8a.apk, one package each (com.dfsrc.probe32 / probe64), so
# both can be installed and their reports compared.
#
# The APKs are signed with a local debug key (out/android/debug.keystore,
# made on first use, never committed).
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
. "$HERE/env.sh"
bash "$HERE/openxr.sh"
OUT=$ROOT/out/android
SRC=$ROOT/src/android/probe
GLUE=$ANDROID_NDK/sources/android/native_app_glue
KS=$OUT/debug.keystore
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storepass android -keypass android \
    -alias dfsrc -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=dfsrc debug" >/dev/null 2>&1

for abi in $DFSRC_ABIS; do
    case $abi in armeabi-v7a) bits=32 ;; *) bits=64 ;; esac
    w=$OUT/probe-$abi; rm -rf "$w"; mkdir -p "$w/lib/$abi"
    xr=$OUT/openxr/$abi
    "$NDK_BIN/clang" --target=$(abi_triple $abi) -O2 -Wall -fPIC -shared \
        -I"$GLUE" -I"$xr/include" "$SRC/probe.c" "$GLUE/android_native_app_glue.c" \
        -L"$xr/lib" -lopenxr_loader -lvulkan -landroid -llog \
        -Wl,-u,ANativeActivity_onCreate -o "$w/lib/$abi/libdfprobe.so"
    cp "$xr/lib/libopenxr_loader.so" "$w/lib/$abi/"
    "$NDK_BIN/llvm-strip" --strip-unneeded "$w"/lib/$abi/*.so
    sed "s/@PKG@/com.dfsrc.probe$bits/; s/@LABEL@/dfprobe $bits-bit/" \
        "$SRC/AndroidManifest.xml" >"$w/AndroidManifest.xml"
    "$BUILD_TOOLS/aapt2" link -o "$w/base.apk" -I "$ANDROID_JAR" \
        --manifest "$w/AndroidManifest.xml"
    (cd "$w" && zip -q -0 -r base.apk lib)      # uncompressed, as extractNativeLibs wants none
    "$BUILD_TOOLS/zipalign" -f -p 4 "$w/base.apk" "$w/aligned.apk"
    "$BUILD_TOOLS/apksigner" sign --ks "$KS" --ks-pass pass:android \
        --out "$OUT/dfprobe-$abi.apk" "$w/aligned.apk"
    echo "probe: $OUT/dfprobe-$abi.apk"
done
