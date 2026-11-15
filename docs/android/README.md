# Android

NXKit has an initial Android backend for Android 10 (API 29) and newer,
`arm64-v8a`, and Vulkan 1.1. Both component kits remain optional and depend on
UIKitCore. The Demo packages both kits. The initial implementation has been
smoke-tested on a physical Xiaomi Pad 8 Pro running Android 16; other Android
versions and GPU families remain unverified.

SDL 3 owns the Activity lifecycle, native window, touch/mouse/gamepad events,
orientation and window sizing. Skia Graphite uses the native Vulkan driver.
Sampleable/transfer-capable swapchain images are rendered directly; surfaces
without those usage flags retain a texture-backed intermediate for backdrop
sampling. Coverage anti-aliasing avoids expensive full-image internal MSAA
loads/resolves while retaining native output resolution. Acquisition and presentation
use explicit semaphores, with a render-complete semaphore per swapchain image.
System fonts come from Skia's Android/FreeType font manager; SkParagraph/HarfBuzz shapes text with ICU
Unicode services.
Android density and live SDL safe areas determine point geometry; insets are
polled even if window bounds and traits remain unchanged. System theme is read
from SDL. Surface loss, out-of-date swapchains, and background/foreground cycles
recreate the presentation surface on the application thread. Device loss ends
the run loop; it does not attempt transparent GPU-resource recovery.
Rotation retries until SDL pixel dimensions and the native swapchain extent agree.
A usable `VK_SUBOPTIMAL_KHR` presentation does not trigger a rebuild every frame.

## Build

Install JDK 17 or newer, Android SDK platform/build-tools 35, NDK
`29.0.14206865`, and SDK CMake `3.31.6` using Android Studio's SDK Manager.
Accept their licenses there. Set `ANDROID_HOME` and `ANDROID_NDK_HOME` to your
local installations. Initialize submodules as described in the root README;
Skia's external dependencies must also be present (`tools/git-sync-deps` in
`Submodules/skia` if needed). Do not mix Android archives with Apple/Switch ones.

From the repository root:

```sh
export ANDROID_HOME="$HOME/Library/Android/sdk" # macOS default; adjust elsewhere
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/29.0.14206865"
scripts/android/build_skia.sh
cd Demo/android
./gradlew :app:assembleDebug
```

The first build downloads Gradle and the Android Gradle plugin. Skia archives
are built in `Submodules/skia/out/android-arm64`. `SKIA_ANDROID_OUT_DIR` overrides
the script output; pass the same absolute path as CMake's `SKIA_ANDROID_OUT_DIR`
when changing it. `NXKIT_BUILD_JOBS` sets Skia's Ninja parallelism (default 8).
CMake verifies all required archives and fails clearly if they are missing.

The Demo embeds resources through the existing host `Demo/libromfs-generator`.
To rebuild that tool for a different host, run from the repository root:

```sh
cmake -S Submodules/libromfs/generator -B Demo/build/libromfs-host
cmake --build Demo/build/libromfs-host -j
cp Demo/build/libromfs-host/libromfs-generator Demo/libromfs-generator
```

Do this before cross-compiling. Android native code is position independent and uses
`c++_shared` consistently. `libSDL3.so`, `libmain.so`, and `libc++_shared.so` are
packaged together; the SDL Java sources are taken directly from the submodule.
NDK r29 supplies 16 KB page-compatible native linkage.
The Demo enables `NXKIT_ANDROID_OPTIMIZED_DEBUG` by default: native Debug C++ code
uses `-O2` with debug symbols. Disable that CMake option for instruction-level
debugging. This option is scoped to the Demo, not applications embedding Core.

The APK is `Demo/android/app/build/outputs/apk/debug/app-debug.apk`.
For a connected, authorized USB-debugging device:

```sh
adb devices -l
./gradlew :app:installDebug
adb shell am start -n org.nxkit.demo/.MainActivity
adb logcat -s SDL Skia AndroidRuntime
```

The default Android system Back action leaves the Activity. Connecting it to
NXKit navigation/pop behavior is not implemented. There is no IME/text editing,
accessibility bridge, native system-symbol provider, or rounded-display-corner
query. Those remain separate work;
text display, portable input, and the existing component APIs share Core behavior.

## Performance diagnostics

The default Android path uses native-resolution coverage AA and direct
presentation where supported. `NXKIT_ANDROID_MSAA=1` restores internal MSAA for
comparisons; `NXKIT_ANDROID_INTERMEDIATE_SURFACE=1` restores the intermediate.
The Demo exposes these through explicit diagnostic intent extras and resets them
on an ordinary launch. `scripts/android/profile_rendering.py` runs a finite real
full-screen replay, records Graphite GPU/CPU timings and measures actual
SurfaceFlinger presentation intervals. Profiling stays off in ordinary launches.
See [measurements, image checks and remaining 120 Hz limits](../performance-android-20261107/README.md).

## Verification

`NXKitAndroidWindowGeometryTests` runs on any supported host with
`UIKITCORE_BUILD_TESTS=ON`; it covers 3x portrait geometry, rotated cutouts,
density changes, malformed rectangles, empty windows and invalid scale values.
`NXKitLayoutPassTests` covers safe-area-only changes on an otherwise clean frame.

Use this checklist when extending device coverage:

1. Cold launch; check labels, Unicode fallback, bundled images/XML, navigation,
   tabs, glass and scroll effects. Check the logs for Vulkan/Graphite errors.
2. Tap and drag controls and scroll views. Confirm a tap fires once; attach a
   mouse/gamepad when available and check focus and pointer alignment.
3. Rotate both directions, resize in split screen and change display density.
   Check bounds, traits, crisp text, safe areas and touch alignment each time.
4. Toggle system light/dark mode and system-bar visibility without resizing.
   Verify appearance and safe areas update on the next application frame.
5. Background/resume and lock/unlock repeatedly, including after a rotation.
   Check that rendering resumes and no stale presentation surface is used.
6. Leave with system Back, relaunch, then repeat from a force-stopped process.

Runtime checks and GPU appearance cannot be inferred from a successful APK build.

## Shader precompilation

Android uses Graphite's persistent Vulkan pipeline storage plus startup replay of
serialized pipeline keys. A private runtime-effect factory records the SkSL used
by Core and UIKit materials; a subsequent launch registers that catalog before
creating the Graphite context. This makes the glass shader/blender pipelines
serializable, rather than warming only basic shapes, images and text. Core does
not instantiate or depend on either component kit.
Controls reuse the catalog's prepared SkSL objects, avoiding repeated frontend
parsing when their runtime shaders/blenders are created. A live catalog retains
its index order across same-process context recreation, even after cache loss.

The application, material sources and exact Skia archive define a shader ABI.
Checksummed cache files reject stale/truncated data. Native Vulkan payloads also
require matching vendor/device IDs, driver version and pipeline-cache UUID.
Pipeline keys validate their runtime-effect catalog prefix so adding effects
does not reorder the stable indices used by existing keys. Unseen effects or
unsupported combinations retain runtime compilation as a correctness fallback.
The pinned Skia supports at most 100 registered custom effects.

Caches live under the application's private Android cache directory at
`NXKit/Vulkan/<ABI>/`. New pipelines are checkpointed between frames after a
quiet interval, on observed background transitions, and during orderly shutdown. Files
use temporary-file writes, flush/fsync and atomic replacement; cache loss or OS
eviction causes regeneration. No storage permission is required.
SDL can suspend event pumping during Android pause, so a background checkpoint
is best effort; newly discovered pipelines are not guaranteed to survive an
immediate process kill before an idle or orderly-shutdown checkpoint.

To compile and package the Demo's real materials on an authorized device:

```sh
python3 scripts/android/bake_shaders.py --serial DEVICE_SERIAL --both-themes
```

The helper builds/installs the Debug APK, runs the shared Vulkan material fixture
to discover effects, repeats registered-pipeline capture until both appearances
stop creating pipelines for two consecutive rounds (with a bounded retry count), exports the
native cache/effect catalog/keys, rebuilds the APK with those seeds, and validates
a fresh process that ignores the device's cache files. Validation rejects runtime
graphics-pipeline creation in the covered fixture. It leaves the ordinary Demo
installed. Logs and a validation manifest are retained under
`Demo/build/android-shaders/<ABI>/` alongside the seed files. Build dependencies
and source changes invalidate the ABI automatically; rerun the bake after them.
`NXKIT_ANDROID_SHADER_SEED_ROOT` overrides the CMake seed root and
`NXKIT_ANDROID_SHADER_SOURCES` adds application shader inputs outside `app/`.
After a successful base bake, extend the current device/seed catalog to cover
the finite full-screen navigation and live lens replays as well:

```sh
python3 scripts/android/bake_shaders.py --serial DEVICE_SERIAL --both-themes --extend-performance-replays
```

This repeats newly discovered replay pipelines until they settle, rebuilds the
APK and rejects runtime/unkeyed creation in both the original 36-stage fixture
and fresh bundled-only replays. It preserves the original runtime-effect index
prefix and records separate replay counters in the manifest. It requires an
existing successful base bake for the current shader ABI.

`--both-themes` covers light and dark appearance and restores the original
system theme even if validation fails; omit it to keep the current appearance
throughout the bake. Cache serialization waits for actual rendering idle so
writing the cache does not add disk I/O to an active gesture.
Coverage includes the ordinary NXKit menu shell, animated menu-to-glass push/pop,
full-screen scrolling, material galleries, lens states, grouped stress, tabs,
XML and system controls. The menu path matters: isolated material rendering does
not capture every pipeline used by normal navigation.
Compatible device caches are retained during capture. Exercising additional
screens or physical touch/background/resume paths before running the helper
contributes those pipelines to the exported seed as well.

Native GPU binaries cannot cover every Android driver in one harvest. A device
with another driver rejects incompatible native data, precompiles the portable
catalog at launch and persists its own cache. The first compilation cost moves
to launch; this does not eliminate GPU rendering cost or guarantee 120fps.
Applications with custom runtime shaders or additional screens must extend
their capture coverage. Precompiled materials retain normal runtime fallbacks.

The 2026-11-07 native-resolution rendering follow-up and replay extension bundle 23 runtime effects,
137 pipeline keys and a 4,232,801-byte native Vulkan cache envelope. Two consecutive capture
rounds settled in both appearances. Fresh processes ignoring all device cache
files then produced:

| Appearance | Saved keys prepared | Runtime graphics pipelines | Unkeyed pipelines | Pipeline prewarm time |
| --- | ---: | ---: | ---: | ---: |
| Dark | 137/137 | 0 | 0 | 107.8 ms |
| Light | 137/137 | 0 | 0 | 100.5 ms |

Each fixture validation completed all 36 stages and orderly cache teardown.
Fresh bundled-only full-screen/navigation and lens replays also reported zero
runtime and zero unkeyed pipelines in both themes. The APK
passes the 16 KB ZIP alignment check. Evidence is under
`Demo/build/android-shaders/d21ca639c8d5c8091c2a826419e42ea9856b158e71e83ef0229adcbccb68bfb4/`:
`manifest.json`, capture logs and bundled-validation logs. The APK SHA-256 is
`4f7952e8dafe68b3b91fe195be1861cf068bcb9acabee32a3049d3d70af89347`.
The [retained verification manifest](../performance-android-20261107/shader-verification.json)
records its capture rounds and strict validation counters. Full generated logs
remain in the ignored build directory; source changes require a new bake rather
than reusing this ABI's seed. This supersedes the earlier 131-key MSAA/intermediate
APK; its runtime catalogs and native GPU cache remain separate by shader ABI.

## Frame pacing

On API 30+, the backend requests the framework's active frame rate through
`ANativeWindow_setFrameRate`, with a short hold before releasing that request at
idle. API 29 retains the system-selected display mode. The OS still controls the
actual mode. Refresh requests do not guarantee that rendering meets every deadline.

For actual presentation intervals, open the desired screen, then run from the
repository root (coordinates are device pixels):

```sh
python3 scripts/android/measure_frames.py --serial DEVICE_SERIAL \
  --swipe 1100 600 1100 2600 --duration-ms 6000 --sample-after 3
```

The script clears old presentation history and samples SurfaceFlinger while the gesture is still active; sampling
after release would mix animation pacing with intentional idle-rate changes.
It reports the interval histogram and both mean and median rates, including
missed frames. Optional CPU diagnostics can be enabled with
`./gradlew :app:assembleDebug -PnxkitFrameMetrics=1`; ordinary builds disable them.

On the tablet at native 2136×3200 resolution, a warmed menu scroll produced
124 consecutive 8.33ms intervals (120fps mean). Full-screen glass was substantially
slower: an earlier capture mixed 8.33ms/16.67ms intervals (about 86fps mean), while
longer sustained drags on the initial APK produced roughly 26–30fps. That initial
100-interval capture contains 39 at 33.33ms, 58 at 41.67ms and 3 at 50ms.
Raw [menu](evidence/menu-frames.json) and [glass](evidence/glass-frames.json)
captures retain the measured intervals. This is high-refresh support, not
sustained 120fps in every scene.
Those measurements precede the shader-cache integration. Cold material/pipeline
compilation also caused additional stalls; precompilation addresses that startup
work separately from the heavier glass rendering cost.
That initial opt-in CPU profile averaged about 5ms recording the layer tree, 3.6ms
flushing Graphite and 28ms inside `vkQueuePresentKHR` during sustained glass drags;
image acquisition stayed around 0.04ms. These are CPU wall times, including
driver/queue waits, not GPU timestamp measurements. An initial multisampling experiment was
reverted. The later controlled coverage-AA/direct-rendering comparison, GPU
timestamps and fresh shader-cache verification are documented in the
[native-resolution follow-up](../performance-android-20261107/README.md).

## Build and device evidence (2026-11-07)

- Skia Android arm64 release archives built successfully with NDK
  `29.0.14206865`; the precompile-enabled release rebuild completed all 1738
  Ninja steps and applies the shared builtin-effect replay patch.
- Android NDK syntax checks passed for the renderer, SDL base, application input
  and window integration.
- macOS regression targets `NXKitAndroidWindowGeometryTests`,
  `NXKitLayoutPassTests`, `NXKitTouchDeliveryTests`,
  `NXKitPressLifecycleTests` and `NXKitDispatchQueueTests`: **5/5 passed**.
- Shader follow-up host regressions `NXKitRuntimeEffectFactoryTests`,
  `NXKitAndroidCacheFormatTests`, `NXKitSwitchCacheFormatTests` and
  `NXKitGlassMaterialTests`: **4/4 passed**. They cover prepared-effect reuse,
  concurrent capture, stable context-recreation indices, malformed caches,
  GPU/driver/ABI validation and the unchanged Switch envelope.
- Switch Core/UIKit/NXKit libraries compile with the shared factory/envelope
  changes. The full Switch Demo link remains blocked by missing `RuntimeShader`
  overloads in its existing Skia archive; no new Switch hardware validation is
  claimed for this change.
- Connected Xiaomi Pad 8 Pro: Android 16, arm64-v8a, physical display
  2136×3200 at density 440, Adreno 830 Vulkan 1.3.284. Initial smoke verification used
  the default USB ADB server on port 5037; the performance follow-up used the
  same tablet through the existing ADB server on port 5038.
- `:app:assembleDebug`: **BUILD SUCCESSFUL**; debug APK is about 36 MB and
  packages the arm64 application, SDL and shared C++ runtime.
- `zipalign -c -P 16 4`: passed. Application ELF LOAD segments have `0x4000`
  alignment; the dynamic symbol table exports `SDL_main`.
- APK installed after enabling Xiaomi's Install via USB setting. Cold launch,
  embedded XML/images/vector assets, system fonts, touch navigation, scrolling,
  glass rendering, portrait/landscape/portrait resizing and light/dark appearance
  passed visual checks. System-bar icon colors follow theme changes.
- Background/resume after rotation recreated the surface and rendered correctly
  in the same application process. Hardware Back now returns to the launcher and
  relaunch resumes correctly; it does not route NXKit navigation. Force-stop/cold
  relaunch also passed. Device logs show Vulkan/Graphite initialization without
  shader/pipeline failures or fatal signals during these checks. Original dark
  mode and automatic rotation settings were restored after testing.
- Mouse/gamepad hardware, split-screen, lock/unlock, other densities/devices and
  broad lifecycle/conformance stress tests remain unverified. Geometry/density
  edge cases have host tests but are not substitutes for device coverage.

Platform references: [SDL Android integration](https://wiki.libsdl.org/SDL3/README-android),
[SDL safe areas](https://wiki.libsdl.org/SDL3/SDL_GetWindowSafeArea), and
[Android Vulkan support](https://developer.android.com/games/develop/vulkan/native-engine-support).
Frame-rate requests follow the [native window API](https://developer.android.com/ndk/reference/group/a-native-window).
