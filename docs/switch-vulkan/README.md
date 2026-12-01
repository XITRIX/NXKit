# Switch Graphite Vulkan and shader compilation

The Switch backend uses native Skia Graphite Vulkan → Horizon NVK. It no longer
creates a Dawn instance, WebGPU device or EGL presentation surface. SDL
continues to own lifecycle, gamepad/touch input and window size. Vulkan uses
`VK_NN_vi_surface` with libnx's `NWindow` because this SDL Switch backend does
not implement an SDL Vulkan surface hook. Apple Metal backends are unchanged.

## Dependencies

From the repository root:

```sh
python3 scripts/switch/fetch_nvk.py
sh scripts/switch/build_skia.sh
cmake -S Demo -B Demo/build/switch -DPLATFORM_SWITCH=ON
cmake --build Demo/build/switch --target ThorVGApp.nro -j8
```

The driver SDK is the checksummed `nvk-switch-mesa-25.0.7-r1` release from
[jhuz0/nvk-switch](https://github.com/jhuz0/nvk-switch), built from the
Horizon nxvk port. The archive SHA-256 is
`4ab244f982dc078aaff8c58640d7cf8a0f3ab43bbf2daadfd00c02fbf352af86`;
the library SHA-256 is
`ff65a74b46fe749f6be73eac3c8968d70e312c7646f815f26b69f4aa35737d26`.
It is installed only in this checkout, not into system portlibs. Its source
and packaging workflow are linked by the release repository. Required notices
are retained in `licenses/NVK-Switch-NOTICE.md` and copied into the package.
This is an experimental driver, not a claim of Vulkan conformance on Switch.

`build_skia.sh` idempotently applies the checked-in
`skia-builtin-effect-replay.patch` before compiling. It initializes builtin
runtime-effect metadata when a serialized key is decoded in a fresh process,
fixing the pinned Skia revision's b/238759147 TODO. The fix runs inside Skia;
NXKit does not depend on private Graphite object layouts.

Skia is built separately into `out/horizon-vulkan`, preserving the former
`out/horizon` archives for comparison. The CMake dependency paths are
`NXKIT_SWITCH_NVK_ROOT` and `NXKIT_SWITCH_SKIA_OUT`. SDL's Switch support still
links its existing GL/EGL support objects; NXKit does not use them to render.
No Dawn archive or WebGPU headers are required by the new backend.

## Presentation and memory

The renderer selects a graphics queue that also supports the VI surface,
enables only supported Skia-preferred features/extensions, checks the required
swapchain sampling/copy usages and uses FIFO presentation. Graphite waits on
the image-acquire semaphore and transitions the target to
`VK_IMAGE_LAYOUT_PRESENT_SRC_KHR` before signaling presentation. Render-finished
semaphores belong to swapchain images. Acquire semaphores are released only
when their recording completes. Submission failures stop the run loop rather
than presenting while waiting on an unsignaled semaphore.

Resize waits for Graphite and presentation before replacing the swapchain;
out-of-date/suboptimal images trigger recreation. Teardown drains recorder
work, waits for the Vulkan device, releases wrapped surfaces and swapchain,
then destroys recorder/context, VMA, device, surface and instance before the
homebrew runtime hands the process back to the launcher.

The pinned NVK build exposes one host-visible/coherent/cached memory type
(`0xe`) without the `DEVICE_LOCAL` bit. Skia's stock allocator rejects this
for GPU-only resources. The platform allocator uses Skia's existing VMA
implementation with locality as a preference and preserves allocation
alignment, mapping, protected-memory requirements and noncoherent
flush/invalidation metadata. Its Skia-derived allocation metadata handling is
attributed under `licenses/Skia-Vulkan-Allocator-LICENSE`.

## Shared shader baker

In a configured Switch consumer build tree:

```sh
cmake --build <build-dir> --target NXKitShaderBaker.nro
# Copy NXKitShaderBaker.nro to /switch/ and launch it from the homebrew menu.
cmake --build <build-dir> --target NXKit.switch-shader-import
cmake --build <build-dir> --target <app>.nro
```

Configure `NXKIT_SWITCH_ADDRESS` for FTP import or `NXKIT_SWITCH_SD_ROOT`
for a mounted card. FTP defaults to `NXKIT_SWITCH_FTP_PORT=5000`. Set
`NXKIT_SWITCH_FTP_USER` and `NXKIT_SWITCH_FTP_PASSWORD` in the environment
when required.

The standalone tool renders primitives, gradients, images and text, plus
regular and clear glass, grouped glass, lens and variable blur when UIKit is
enabled. It uses both RGBA and BGRA render targets at 1× and 1.5×. The first
offscreen pass discovers runtime effects. A second Graphite context registers
those effects with stable IDs, batches the base precompile list, runs the
same cases, and exports the Vulkan cache, the effect catalog, and Graphite keys.
The importer checks the completed run and validates the three files together.

The seed root defaults to `<source-dir>/build/switch-shaders`. Several apps
can select the same path with `NXKIT_SWITCH_SHADER_SEED_ROOT`. Each bundle
lives in its renderer ABI directory. The ABI covers the selected renderer
sources, recipes, component flags, Skia library, and Vulkan driver archive.
Ordinary application sources and assets are outside that fingerprint.

Apps with their own rendering can set
`NXKIT_SWITCH_SHADER_BAKE_RECIPE_SOURCES` to an absolute, semicolon-separated
list of translation units. Supply
`NXKit::appendSwitchShaderBakeScenes(std::vector<SkiaCtx_switch::ShaderBakeScene>&)`
in those sources. Each callback receives the offscreen canvas and a prepared
window for that render target. The configured recipes participate in the ABI.

## Runtime behavior and coverage

At context creation Graphite checks matching SD or bundled seed data. Vulkan
also checks the vendor, device, and pipeline cache UUID. Graphite key replay
requires the matching runtime effect catalog. The normal renderer can compile
any missing variants and records serializable keys during rendering.

The coverage mode ignores writable caches and the base precompile list.
Set `NXKIT_SWITCH_BUNDLED_CACHE_ONLY=1` with a fresh 32-digit hexadecimal
`NXKIT_SWITCH_SHADER_BAKE_ID` before initializing NXKit. The log reports
successful bundled key replay, pipelines compiled during the app run, and
which misses have no serializable key. ReManga uses its offline UI replay
for this check. Private app effects and unexercised filter, clip, group-size,
or target combinations can produce misses.

The earlier Demo `ThorVGApp.switch-shaders` target remains available for
its gallery-specific coverage workflow.

## Verification

- Native Vulkan Skia archives and the complete Switch Demo build/link/package.
- Link command has NVK and no Dawn archive.
- Host cache-format regression checks round trips, stale ABIs, wrong kinds,
  corruption, truncation, trailing data and overflowing size declarations.
- Host SD-file replacement regression covers rename-without-overwrite, POSIX
  replacement, failed install/rollback, preserved recovery and stale backup.
- The C/C++ TLS configure/reconfigure regression passes for both languages.
- The display-link regression reproduces a heap use-after-free with the former
  implementation and passes with the fix under AddressSanitizer/UBSan.
- The iOS arm64 Debug Demo builds with signing disabled after the shared-loop
  changes.
- Hardware Vulkan initialization, frame presentation, all 28 bake stages,
  orderly exit and export of a 2,453,320-byte native cache pass. The retained
  `bake-cold.log` records this run.
- Fresh-process serialized-key replay exposed Skia's uninitialized builtin
  runtime-effect snippets (`ShaderCodeDictionary::getEntry`, b/238759147).
  A null snippet name throws `std::logic_error`; the abort returns through
  libnx and Sphaira then crashes during handoff, obscuring the original stack.
  `bundled-replay-crash-symbolicated.txt` recovers the retained NXKit frames.
  The checked-in Skia patch now initializes builtin snippets during lookup.
  An initial application-side workaround used an inline private accessor with
  a mismatched `GPU_TEST_UTILS` layout and froze at key 1; that workaround was
  removed. The corrected library replays all 51 keys and renders all 28 stages.
  This exposed fsdev rename-overwrite failures during cache persistence; the
  replacement transaction now has rollback/recovery regression coverage and
  passes the final cold and bundled-only hardware runs, including replacement
  of existing native-cache and key files. `bake-bundled.log` records all 51 key
  replays, first presentation, 28 stages, successful save and normal exit.

The manually renamed caches for ABI
`2db5c460dd748bc7e651c407658fd44f08b9ff062b902dee34be61ed9ad159e6`
were restored to `pipeline.cache` and `pipeline.keys` on SD. Bundled-only
validation now ignores SD caches without renaming files. The earlier unverified
package remains separately under `switch-package-unverified-2db5c460`; the
normal package path now contains the verified result of both hardware passes.
The manifest records its ABI, NRO SHA-256 and bundled-cache validation.

The verified NRO is installed at `/switch/ThorVGApp.nro`. FTP readback matches
SHA-256 `dcb7d5bc6bae5f5e36fc5da80853619b72035c449c62e373a1b4495f0892a0f0`.
The canonical SD file already matched the verified build, so no duplicate
backup was created. `deployment.json` records the check. A subsequent normal
Demo launch loaded 51 saved keys and presented at least 600 frames without a
reported rendering error; see `normal-launch.log`.

On 2026-11-02, the user confirmed that the normal Demo UI is visible and
responds to controls on the physical Switch with the verified Vulkan/NVK build
and baked cache. This confirms the smoke test; it is not a performance benchmark.
