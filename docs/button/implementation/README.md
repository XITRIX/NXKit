# Modern button implementation and verification

The UIKit module now implements the configuration-based UIButton path. Its
arbitrary UIView **content provider** works with every standard configuration:
it replaces the label arrangement while the button retains its style, glass,
pressed feedback, disabled dimming, focus and activation. It is a portable
extension, not a thirteenth button style.

The playground is **iOS fullscreen demo → System UI elements → Button**, beside
Slider and Switch. It exposes all twelve styles, sizes/corners, roles, title and
subtitle, attributed text, symbols and placement, spacing, colors, activity,
selection, menus, pointer effects and state updates. The custom label example
uses the same content-provider API available to applications.

See [API usage and supported boundaries](../../controls/UIButton.md) and the
[native investigation](../native/README.md). The reference is iOS **27.0
(24A434)**, compiled with the **27.1 SDK**. These are deliberately distinguished.

## Behavioral corrections from native evidence

- Configuration copies preserve authored colors and automatic defaults through
  normal/disabled/selected round trips. Factory action title precedence,
  update coalescing, callback ordering and nil frame-initialized configurations
  follow the retained UIKit probes.
- An inside-up activation changes automatic selection before touch-up and
  primary callbacks. Direct primary dispatch does not toggle. A selection menu
  initializes from an already-selected action; its action callback observes the
  preceding label and held state before the label changes.
- Image layout measures the alignment rectangle, placing the full image outside
  that rectangle where necessary. Symbols use a large-scale fallback, with
  explicitly configured source-image metrics taking precedence over preferred
  button metrics. Native lookup receives display-scale traits before
  rasterization, so 3× alignment metrics do not inherit a headless process's
  1× defaults. Automatic title alignment follows image placement.
- Selected regular glass has an additional accent fill, while its material tint
  remains unset. Prominent clear glass uses the captured neutral material tint;
  prominent glass has a neutral disabled tint. Authored highlighted state alone
  does not physically inflate the glass. Actual admitted touch/press tracking
  drives deformation through the shared material.
- The content-provider result is ignored if its callback clears/replaces the
  provider or installs a direct view. Pointer callbacks can disable or replace
  themselves without restoring stale cursor or preview state.

Sizing derives from content, bounds and insets; captured reference dimensions
are test fixtures, not hardcoded component frames. UIKitCore owns the neutral
text/image/menu/hover infrastructure and remains independent of either kit.

## Reproduction

Enable the existing module test options, then build/run `NXKitButtonTests`,
`UIKitCoreLabelConfigurationTests`, `UIKitCoreHoverTests` and `DemoListScrollTests`.
The raster equivalents are `ButtonTests`, `LabelConfigurationTests`, `HoverTests`
and `DemoListScrollTests` under `Demo/GlassComparison/RasterTests`.

`ButtonTests --render <directory>` creates the matched light/dark gallery at
440×956 points and 1320×2868 pixels. `MetalNavigationBenchmark <output.csv>
--controls-gallery --passes 1` follows the real Demo navigation, exercises its
live settings and all button factory/state combinations, opens/dismisses a
selection menu and checks that the styled UIView provider is installed. Add
`--light` for the other appearance and `--snapshots <prefix>` for live-page
captures. This harness records synchronous offscreen Metal work, not display
refresh rate or physical-device thermal behavior.

## Remaining boundaries

Deprecated per-state appearance APIs are deliberately not expanded. Platform
accessibility, Dynamic Type/RTL, full Catalyst idiom behavior, native pointer and
context-menu presentation, all menu variations, and per-symbol contour morphs
are not complete compatibility claims. Symbol replacement currently uses a
typed crossfade/scale transition. The shared glass renderer retains its
documented optical approximation. No phone performance or pixel-identical
UIKit claim follows from these tests; the API tracker remains **Partial**.

## Final checks

[The verification record](verification.json) retains source hashes, regression
results, build logs and cold-cache replay summaries. Simulator and Raster pass
172 button cases, 65 label/image cases, 40 routed Demo cases and independent
hover tests. Existing control/scroll, Slider, Switch, navigation, interactive-pop,
tab and Core module-boundary checks also pass. The Simulator app builds and
launches through its actual SDL/Graphite backend; the final macOS UIKit module
build passes.

The rebuilt offline package has 260 Metal libraries and 220 pipeline descriptions.
Separate empty-cache, bundled-only runs render 1,139 frames across both control
galleries and 2/3/4/5-item tab lens motion, with zero runtime source compilation
and zero additional pipeline compilation while rendering. Simulator prepares
220 known pipelines at startup from bundled IR; this is distinct from a strict
physical-device binary-archive hit and from displayed FPS or thermal evidence.
The compressed CSVs and build logs are retained beside the verification record.

[Matched galleries and remaining optical differences](GALLERY.md) include the
dark selected regular-glass face-lighting difference. These measurements do not
hide that remaining shared-renderer approximation.
