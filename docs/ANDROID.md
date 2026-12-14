# Android and the Quest

## Tools

* NDK r30 (`$ANDROID_NDK`, default `/opt/android/android-ndk-r30`)
* SDK with `build-tools/35.0.0` and `platforms/android-32` (`$ANDROID_SDK`,
  default `/opt/android/sdk`), and a JDK (for `keytool`, `apksigner`)
* cmake and ninja (for the OpenXR loader)

All come from dl.google.com: the NDK and `commandlinetools` zips from the
NDK and command-line tools pages, then

    sdkmanager --sdk_root=$ANDROID_SDK "build-tools;35.0.0" "platforms;android-32"

## The OpenXR loader

`build/android/openxr.sh` builds Khronos' loader (`ext/openxr`, the
OpenXR-SDK-Source submodule at release-1.1.65, Apache-2.0) for each ABI
into `out/android/openxr/<abi>/`. Meta's runtime works with the Khronos
loader from 1.0.34 on.

## The probe

`build/android/probe.sh` makes two APKs in `out/android/`:
`dfprobe-armeabi-v7a.apk` (package `com.dfsrc.probe32`) and
`dfprobe-arm64-v8a.apk` (`com.dfsrc.probe64`). Each reads, in its own
width, what the headset offers the port: the Vulkan features and
extensions DXVK requires, the texture formats the game uses (DXT above
all), and the OpenXR runtime with its extensions and views. It writes the
report to logcat (tag `dfprobe`) and to a file, then closes; there is
nothing to see in the headset.

On the Quest (developer mode on, USB to the PC):

    adb install -r dfprobe-armeabi-v7a.apk
    adb install -r dfprobe-arm64-v8a.apk
    adb shell am start -W -n com.dfsrc.probe32/android.app.NativeActivity; sleep 5
    adb shell am start -W -n com.dfsrc.probe64/android.app.NativeActivity; sleep 5
    adb pull /sdcard/Android/data/com.dfsrc.probe32/files/probe.txt probe32.txt
    adb pull /sdcard/Android/data/com.dfsrc.probe64/files/probe.txt probe64.txt

They can also be started from the library (Unknown Sources); then pull
the files as above, or `adb logcat -d -s dfprobe`. (`monkey -p` does not
find the activity on the Quest; `am start -n` names it directly.) If a
report is missing: `adb logcat -d -s dfprobe ActivityManager AndroidRuntime
DEBUG`.

The APKs are signed with a local debug key, `out/android/debug.keystore`,
made on the first build and never committed.
