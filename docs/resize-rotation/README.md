# Window resize and rotation

Desktop window resizing draws synchronously from SDL's native main-thread expose callbacks, including AppKit's modal live-resize loop. The render-only path updates geometry and traits, runs layout, and presents without polling events, running dispatch callbacks, or sleeping. Nested exposes cannot reenter the render path.

On iOS, the native window supplies the current model bounds, safe-area insets, scene activation state, and display density. SDL's keyboard host can have different bounds. SDL's keyboard notifications leave the root frame under UIKit's control when there is no text-input avoidance rectangle. When a client requests avoidance on a window scene, SDL uses that window's bounds for its adjustment.

During a native size transition, SDL forwards the coordinator from the existing root controller. UIKit transforms the Metal view. NXKit computes intermediate viewport and safe-area geometry for an estimated presentation time. It uses recent drawable presentation latency to predict that time, then submits each completed frame for the next available presentation. The prediction is bounded by the display interval and two 60 Hz frame periods. Shared layout and rasterization run for each submitted sample.

The iOS renderer reserves a single drawable extent derived from both endpoint sizes. It maps each independently laid-out frame into that backing texture, and the Metal layer maps the texture to the live native view bounds. The temporary raster density is capped to bound the per-frame GPU work. Holding the drawable size removes pool reallocations that can discard queued frames. Main-thread layout can overlap the previous GPU submission. The renderer restores the full native backing at settlement and refreshes the current model after foreground activation.

On displays above 60 Hz, the first active render within 750 ms of restoring
the native backing uses a `CAMetalDisplayLink` on iOS 17 and later. Core
Animation supplies the drawable and the renderer queues its presentation on
Metal after submitting the Graphite work. The link stays active until activity
settles, another rotation starts, or scene activation changes. Idle pacing
and devices without the Metal display link use the existing path.

After a transition ends or the scene becomes active, the live window bounds and insets are authoritative. Nonanimated geometry changes bypass the idle render deadline on the next run-loop wake. This uses the SDL root and display clock it already belongs to. No native layout views are created during app execution.

[ProMotion display timing](https://developer.apple.com/documentation/quartzcore/optimizing-iphone-and-ipad-apps-to-support-promotion-displays) · [Timed drawable presentation](https://developer.apple.com/documentation/metal/mtlcommandbuffer/present(_:attime:))

The shared layout pass resolves pending safe-area insets before returning a view's layout margins. This matters when a cell resizes its content view and immediately uses its margins to measure or position wrapping content. An explicit descendant `layoutIfNeeded()` can run inside container layout before the main tree walk reaches intermediate hosts. It refreshes pending safe areas from those ancestors before laying out the subtree so the first fitting pass sees current bounds and insets.

## Rotation timing on an iPhone

Launch with `NXKIT_FRAME_METRICS=1` and rotate while the Details screen is settled. The capture writes `Documents/frame-metrics.csv`. The usual 30-second metrics window flushes the file. Set `NXKIT_FRAME_METRICS_CONSOLE=1` to print the trace to an attached console after 46 seconds with the default replay timing settings.

- `# rotation-start` records the native transition start, duration and endpoint bounds in points.
- `# rotation-tick` records callback and target host times, the scheduling outcome and the CPU frame ID when a draw runs. A zero frame ID means the callback did not reach a measured application frame.
- `# rotation-drawable` records the frame ID, time in `nextDrawable`, acquisition outcome, requested and returned texture sizes in pixels, sampled viewport in points and estimated presentation host time.
- `# collection-sizing` records frame ID, the number of cells fitted across the layout, and wall time spent configuring and fitting those cells.
- Join by frame ID with the existing `cpu`, `gpu` and `present` rows. The presentation row uses Metal's drawable presentation callback and host time. A zero timestamp records a dropped or unpresented drawable.

On the ReManga Details screen, the initial trace found a stale-inset fitting pass per rendered sample and an additional pass while shrinking as the automatic horizontal scroll inset settled. Resolving ancestor safe areas removes the stale-inset pass. A compositional list now tells the scroll view that its content fits the viewport, preventing the shrinking viewport from temporarily appearing to overflow horizontally. Use `NXKIT_GPU_PASS_METRICS=rotation` to sample Metal render stages during live reflow. Use an ordinary frame-metrics run to measure pacing without the stage-counter instrumentation.

## Verification

The portable layout regressions cover explicit nested layout with a resize and inset change before the traversal reaches intervening hosts. A separate regression changes lateral safe-area insets and then resizes a child inside its parent's geometry. It checks that a margin read before a child layout pass uses the new width. The raster harness also draws viewport-dependent children and checks their insets and painted sizes at 60 Hz and 120 Hz, including a skipped tick. Timing checks cover easing, a reversed transition, and background settlement.

The native fixture in `Demo/ResizeComparison` samples the production window bridge with a deliberately displaced root, opens a system keyboard in landscape, and exercises rotation and foreground activation. It checks increasing display timestamps, native scale, intermediate Metal drawable sizes, and the final window model. The fixture exercises the native timing bridge separately from the app’s Graphite render cost. Physical-device rotation smoothness, the full SDL keyboard path, app foregrounding, and iPad multitasking still need runtime verification.

```sh
python3 Demo/ResizeComparison/create_native_project.py /tmp/nxkit-rotation-probe
xcodebuild -project /tmp/nxkit-rotation-probe/Rotation.xcodeproj -scheme Rotation \
  -destination 'platform=iOS Simulator,id=SIMULATOR_UUID' \
  -derivedDataPath /tmp/nxkit-rotation-probe/build test CODE_SIGNING_ALLOWED=NO
```

The fixture writes `Documents/rotation.json` in its simulator data container. The trace includes the target presentation timestamp and sampled geometry for each frame.
