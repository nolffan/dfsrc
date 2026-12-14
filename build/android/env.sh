# Android tool paths, sourced by the build/android scripts.
#
#   $ANDROID_NDK   the NDK (r30 tested); default /opt/android/android-ndk-r30
#   $ANDROID_SDK   the SDK with build-tools/35.0.0 and platforms/android-32;
#                  default /opt/android/sdk
#   $DFSRC_ABIS    the ABIs to build; default "armeabi-v7a arm64-v8a"
#
# The Quest wants minSdk 29-34 and targetSdk 32-34 (Meta's manifest page),
# so both are 32 here.

ANDROID_NDK=${ANDROID_NDK:-/opt/android/android-ndk-r30}
ANDROID_SDK=${ANDROID_SDK:-/opt/android/sdk}
DFSRC_ABIS=${DFSRC_ABIS:-"armeabi-v7a arm64-v8a"}
ANDROID_API=32
BUILD_TOOLS=$ANDROID_SDK/build-tools/35.0.0
ANDROID_JAR=$ANDROID_SDK/platforms/android-$ANDROID_API/android.jar
NDK_BIN=$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin

for f in "$NDK_BIN/clang" "$BUILD_TOOLS/aapt2" "$BUILD_TOOLS/apksigner" "$ANDROID_JAR"; do
    [ -e "$f" ] || { echo "env.sh: missing $f (see docs/ANDROID.md)" >&2; exit 1; }
done

# clang's target triple for an ABI
abi_triple() {
    case $1 in
    armeabi-v7a) echo armv7a-linux-androideabi$ANDROID_API ;;
    arm64-v8a)   echo aarch64-linux-android$ANDROID_API ;;
    *) echo "env.sh: unknown ABI $1" >&2; return 1 ;;
    esac
}
