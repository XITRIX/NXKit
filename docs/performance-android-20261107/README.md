# Android native-resolution performance, 2026-11-07

The Xiaomi Pad 8 Pro's full-screen UIKit layout is GPU-bound. This follow-up
retains its 2136×3200 output, 2.75× UI density, text resolution, material optics,
blur kernels, and scroll effects. **Sustained 120 fps is not achieved.** The
frame budget at 120 Hz is 8.33 ms; the original path takes about 38 ms of GPU
execution during the second scrolling phase.

## Changes

- Render directly into a swapchain image when the surface supports sampled,
  transfer-source and transfer-destination usage, in addition to the existing
  color/input attachment requirements. Otherwise retain the texture-backed
  intermediate surface. This removes one full-screen snapshot/composite.
- Use Skia's coverage AA path on Android. It retains native-resolution
  anti-aliasing while avoiding internal MSAA loads/resolves when backdrop reads
  split the root render pass. The original four-sample path remains available
  as a diagnostic/fallback through `NXKIT_ANDROID_MSAA=1`.
- Skip the lens foreground's seven displaced spectral samples where their
  final edge blend weight is zero. The existing base sample is retained, so
  the output is unchanged. This is a shared material optimization.
- Add opt-in per-frame CPU/Graphite GPU timing, sparse Vulkan render-pass
  attribution and a finite replay of the real full-screen Demo. Profiling is
  disabled in an ordinary launch. A fixed-position snapshot mode permits image
  comparisons without differing scroll positions.

A constant-tail scroll-pocket gradient, explicit blur-loop expansion and a continuous-corner
power reduction were tested and removed because they did not provide a useful,
repeatable gain. Resolution reduction was explicitly excluded by the user.

## Measured optimizations

The AA/direct APK's clean A/B/A comparison presents **36.38 / 25.39 / 36.12 fps**:
optimized, original intermediate/MSAA, optimized again. This is approximately
**43% higher throughput**. Profiling is disabled for all three runs. The final
instrumented run records a second-scroll GPU median of **26.95 ms** (p95
33.97 ms) and CPU recording median of **7.48 ms** (p95 9.88 ms). GPU cost remains
the dominant limit, while CPU tails also exceed a 120 Hz budget. Thermal service
reported status 0 during the repeated clean comparisons; this is not a GPU-clock
or power measurement.

Before the spectral edge guard, live lens lift and drag GPU medians
are 87.48 and 91.60 ms in the initial instrumented run. Those are execution
measurements, not inferred presented FPS. The lens path needs further
optimization too; the full-screen scrolling gain does not establish a 120 fps
result for other scenes.

The zero-edge spectral guard reduces lens-drag GPU median from 91.60 ms to
65.74 ms (about 28% less execution time); discovery, registered and fully warmed
runs measure 65.71/65.77/65.74 ms. The original intermediate/MSAA lens control
measures 105.16 ms. This is still far above the 120 Hz budget.

Both focused lens suites pass (`NXKitLensRefractionTests` and
`NXKitNativeLensProfileTests`). Rebuilt reference/optimized complete raster
images match byte-for-byte for both lens styles in both themes. The reference
and optimized builds use identical surrounding sources. See `measurements.json`
for source hashes and individual timing distributions. The shared shader change
also requires fresh shader capture for archive-only Apple/Switch deployments;
no physical performance gain on those platforms is claimed here.

The AA/direct-rendering measurement ABI is
`d21ca639c8d5c8091c2a826419e42ea9856b158e71e83ef0229adcbccb68bfb4`.
The initial performance-measurement APK SHA-256 is `aebc453b028c3a0f745b156bcc0aa6970210d60ed2bbfb37dec5906f33484fc7`.
The AA/direct replay-extended APK SHA-256 is
`4f7952e8dafe68b3b91fe195be1861cf068bcb9acabee32a3049d3d70af89347`.
It retains that rendering source ABI; the extension adds cached effects and
pipeline keys plus a Demo bundled-only validation intent. Its 23 effects and 137
keys pass fresh bundled-only validation in both themes, with zero runtime and
zero unkeyed graphics pipelines over the 36-stage fixture, full-screen/navigation
replay and live lens replay. Fixture prewarming takes 107.8/100.5 ms. See
`shader-verification-aa-direct.json`.

The Android APK builds and passes `zipalign -c -P 16 4`. Focused host suites
`NXKitRuntimeEffectFactoryTests`, `NXKitAndroidCacheFormatTests`,
`NXKitSwitchCacheFormatTests`, `NXKitGlassMaterialTests` and
`NXKitCornerRenderingTests` pass **5/5**. They verify the retained cache/material
behavior; the Android backend changes also require the physical checks below.

## Physical appearance and lifecycle checks

On the AA/direct APK, fixed native-resolution images match exactly between the
direct and intermediate paths in both themes. Coverage-AA versus original MSAA
differences are confined to edge coverage: maximum 16/255 (dark) and 8/255 (light),
mean differences 0.00210/255 and 0.00218/255; no pixel differs by more than 20/255.
No material, text or output resolution was reduced. Status/gesture bars were
excluded from numerical image comparison.

Portrait → landscape → portrait and background/resume rendered correctly in the
same process. Original rotation/theme settings were restored. The final menu
gesture produced 125 consecutive 8.33 ms presentation intervals, approximately
120 fps. See `lifecycle.json` and `menu-frames.json`. These checks do not establish
120 fps for the heavier full-screen or live lens scenes.

## Initial investigation

Physical device: Xiaomi Pad 8 Pro, Android 16, Adreno 830, native Vulkan driver,
2136×3200 display at density 440. The display was operating at 120 Hz. Thermal
service reported no throttling at the initial baseline. GPU frequency counters
were not readable, so no frequency or power conclusions are made.

| Path | Second-scroll GPU median | Presented mean FPS |
| --- | ---: | ---: |
| Original intermediate + MSAA | 38.17 ms | 25.39 |
| Direct + MSAA, clean presentation control | not instrumented | 26.67 |
| Direct + coverage AA, exploratory control | 26.86 ms | 36.23 |

The first row's CPU recording median was 4.62 ms; acquisition was 0.037 ms.
Coverage AA increased recording cost to about 6.63 ms while lowering GPU cost.
These exploratory runs precede the final bundled-cache rebuild. Final repeated
measurements and build identity are recorded in `measurements.json`.
The old intermediate/MSAA path is available in the same final binary for a
controlled comparison.

Sparse pass attribution found two full-display MSAA passes taking approximately
7.84 and 9.30 ms, plus several 1.7–3.0 ms glass and variable-blur passes. The
proprietary Qualcomm driver uses Skia's full-image MSAA load workaround. The
workaround and Skia's driver-version restrictions were preserved. In particular,
this change does not enable a Vulkan extension rejected by Skia for this driver.
See `gpu-pass-sample.json` for one captured scrolling frame.

A pass timestamp can perturb tile scheduling and includes synchronization
between its endpoints. Pass durations are attribution evidence, not an additive
accounting of fragment work. Graphite elapsed time is execution timing, not FPS;
presentation FPS is calculated from actual SurfaceFlinger presentation stamps.
See the [Vulkan timestamp documentation](https://docs.vulkan.org/samples/latest/samples/api/timestamp_queries/README.html).

The `no-glass` replay substitutes an identity backdrop effect; it does not bypass
the complete filter/lens machinery. Its result is not an additive estimate of
how much glass costs. Isolation modes are diagnostic controls, not quality
settings or production changes.

## Reproduction

Build using `docs/android/README.md`. The script uses the real application run
loop: warmup, twelve seconds of scrolling, eight push/pop pairs, a second scroll,
then idle. GPU statistics come from the second scroll, after initial compilation.
It requests the display's frame rate through normal animation demand.

```sh
python3 scripts/android/profile_rendering.py --serial DEVICE --output /tmp/nxkit-default
python3 scripts/android/profile_rendering.py --serial DEVICE --output /tmp/nxkit-reference --msaa --intermediate
python3 scripts/android/profile_rendering.py --serial DEVICE --output /tmp/nxkit-clean --clean
python3 scripts/android/profile_rendering.py --serial DEVICE --output /tmp/nxkit-passes --gpu-passes
```

Use `--port PORT` when the device belongs to an alternate ADB server. Each full-screen mode
runs for about 46 seconds; `--modes lens` runs for about 66 seconds to include
the lens replay's terminal idle. Output includes raw logs, phase distributions, raw
SurfaceFlinger timestamps, a screenshot, and thermal-service reports. The script
force-stops the Demo and restores an ordinary launch afterward. `--clean`
disables frame/GPU instrumentation and cannot be combined with `--gpu-passes`.

For a fixed image, launch `org.nxkit.demo/.MainActivity` with string extra
`nxkit.performance_mode=snapshot`, wait for layout/compilation to settle and use
`adb exec-out screencap -p`. Boolean `nxkit.msaa=true` selects original AA;
`nxkit.intermediate=true` selects the original presentation path. Boolean
`nxkit.profile=true` enables frame timings and `nxkit.gpu_passes=true` enables
sparse attribution. Normal launches reset these diagnostic settings.

`--bundled-only` on the performance harness ignores device caches. The expanded
shader workflow is:

```sh
python3 scripts/android/bake_shaders.py --serial DEVICE --both-themes
python3 scripts/android/bake_shaders.py --serial DEVICE --both-themes --extend-performance-replays
```

The initial 36-stage capture missed three runtime effects and fourteen pipelines
encountered by the wider full-screen/navigation replay. The live lens replay
found two additional pipeline combinations. Cache extension covers these paths
and validates the fixture and both replays in fresh bundled-only processes.
These are distinct from the original cold-start pipeline count and from steady
rendering cost. Diagnostic reference runs can add their own pipelines too.

Shader-cache rebuilding uses the existing two-theme capture and fresh
bundled-only validation workflow. A new renderer source ABI intentionally does
not reuse the previous APK's cache. See `docs/android/README.md` for that workflow.

## Remaining work

Native-resolution glass, variable blur and root composition still exceed the
120 Hz budget. Further work must reduce their execution cost while preserving
appearance. Broader GPU/driver testing, long thermal runs, split-screen and other
Android versions remain unverified. No physical iOS performance improvement is
claimed by these Android-specific backend changes.
