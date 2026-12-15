# Quest port: status and the open issue (handoff)

Last updated 2026-12-15. Branch `linux-native`. Read with `docs/PORTING.md`
(plan) and `docs/ANDROID.md` (tools, scripts, run steps).

## Where it stands

* **Linux, 32-bit x86:** playable (DXVK native on desktop). Known, deferred:
  menu graphics and cursor missing, occasional instability.
* **64-bit:** compiles, but the game reads ~4,000 struct fields by fixed
  32-bit offsets; parked. The Quest route is **32-bit ARM (armv7)**: Meta's
  runtime runs 32-bit apps (sideloaded; the Store needs 64-bit).
* **armv7:** all 194 game files compile (`DFSRC_ARCH=armv7
  build/linux/probe.sh`); the game is not yet linked into an APK.
* **On the Quest 3 (proven with dxtest):** SDL2 window, DXVK d3d8 device,
  OpenXR session on DXVK's own Vulkan device, a floating screen (quad
  layer) showing the d3d8 back buffer at 72 fps. Clears reach the screen.

## The open issue: DXVK pipelines fail on the Adreno 740

DXVK's log: `DxvkGraphicsPipeline: Failed to compile pipeline: -13`
(VK_ERROR_UNKNOWN) for the fixed-function pipeline (`FF VS` + `FF FS`), so
`DrawPrimitiveUP` returns S_OK but draws nothing (dxtest's pixel readback
confirms). Known so far:

* Device: Adreno 740, driver 0.837.9, Vulkan 1.3.295; DXVK 3.2.1
  (ext/dxvk 167f9de) with `build/android/patches/dxvk-android.patch`.
* Ruled out: vertex input limits (17 of 32 attributes), clip/cull
  distances (combined limit 8), VS/FS interface mismatch.
* The FF shaders are precompiled SPIR-V (src/d3d9/shaders/
  d3d9_fixed_function_*.{vert,frag}; built into
  `d3d9_fixed_function_*.h` in the meson build dir). They pass `spirv-val
  --target-env vulkan1.3` **only with `--scalar-block-layout`**: their
  uniform blocks (`D3D9FixedFunctionVS`, `D3D9SharedPSStage`) use scalar
  layout. Prime suspect: the driver mishandles scalar-layout UBOs although
  it reports `scalarBlockLayout`.
* DXVK's on-device translations of vs.1.1/ps.1.1 (the dxtest "shader
  triangle") are valid SPIR-V too and use VulkanMemoryModel,
  PhysicalStorageBufferAddresses, Int8/Int16 and float controls
  (RoundingModeRTE, DenormFlushToZero, SignedZeroInfNanPreserve).

## Next steps

1. Run dxtest build b77203a or later and collect, in one run (from the PC,
   not inside `adb shell`): `dfxr.log`, `logcat-start.txt`,
   `app_process32_d3d9.log` from `/sdcard/Android/data/com.dfsrc.dxtest/files/`.
   * `logcat-start.txt` should hold the Adreno driver's own reason
     (`AdrenoVK-0: Failed to link shaders` / `Shader compilation failed for
     shaderType: N`).
   * `dfxr.log`'s `frame N:` lines say whether the shader triangle (left)
     and the fixed-function triangle (right) were drawn.
2. If only the shader triangle draws: patch DXVK's FF shaders off scalar
   layout (std140-compatible members, and the matching CPU-side packing in
   d3d9), or find the one construct the driver rejects.
3. If neither draws: something common to DXVK's pipelines (pipeline
   creation flags, spec-constant data, robustness, float controls). Check
   VkPhysicalDeviceFloatControlsProperties against what the shaders use.
4. Then: link the game for armv7 Android in place of dxtest's scene, show
   its back buffer on the dfxr screen, game data folder, controller input.

## Build environment (a fresh machine)

Needs the Android NDK r30, SDK build-tools 35.0.0 and platform 32
(dl.google.com), cmake, ninja, meson, glslang, a JDK. Paths:
`$ANDROID_NDK`, `$ANDROID_SDK` (`build/android/env.sh`). Then
`build/android/dxtest.sh` builds everything (OpenXR loader, SDL2, patched
DXVK, the APK).
