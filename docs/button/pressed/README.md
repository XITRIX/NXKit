# UIButton press and state comparison

Follow-up to the modern button implementation, 2026-11-07, working tree after
`5f1b6b8`. The target is native UIKit on iOS 27; see each capture manifest for
its exact runtime and SDK. The earlier configuration and optical gallery
remains under `../native` and `../implementation`.

## Changes

- Removed the button-owned press spring and its 2.5% shrink in plain, gray,
  tinted, filled and their adaptive aliases. Presses preserve application
  transforms, bounds and layout.
- Factory glass backgrounds now use `UIGlassEffect::isInteractive=true` and the
  existing shared `BackdropEffectView` interaction. Explicit custom effect
  configuration retains its own interactive setting.
- The glass material's rendering transform already encloses its sublayers.
  Removed the second transform previously applied to the fill, which caused
  fill/content separation. Pointer effects explicitly requested by the
  application remain independent of touch feedback.
- UIControl forwards contacts only after its ordinary scroll arbitration has
  admitted tracking. The decorative background's raw touch observer is disabled
  for that control-owned route. Keyboard/controller selection uses the same
  material engine without inventing a physical touch.
- Held materials retire their display link once their spring settles; movement
  and release wake it again. Hiding, disabling, removing or reparenting cancels
  feedback. UIButton's own display link is now only for its activity indicator.
- Dark gray/bordered custom foreground highlight uses UIKit's 10% white blend.
  Selected regular glass uses white even with an explicit base foreground.
  Arbitrary labels use style-dependent opacity instead of dimming every style
  equally; their content remains application-owned.
- Combined states promote selected plain/gray to tinted and selected tinted to
  filled before resolving highlight/disabled colors. The native iOS 27
  selection-update flag is retained but does not suppress that resolution.
  Selected regular glass restores its label/custom foreground while highlighted.
- The disabled semantic fill now uses the measured iOS 27 RGB value 120/120/128.
  Initial button hit testing stays within its bounds; admitted tracking uses
  UIKit's extended continuation area. Glass remains interactive during drag-out
  and settles only after the contact ends.
- Terminal callbacks retain the last `isTouchInside` result independently of
  `isTracking`. Persistent menu actions keep the existing presentation and row
  identities, scroll position and held/highlighted owner state. Row appearance
  refreshes in place; application dismissal/replacement takes precedence.
- Menus/actions are copied into the button. A primary selection menu marks its
  first installed action on when needed, leaving original actions untouched.
  Current title/image inspection updates immediately; the configuration value
  and rendered label update during the normal configuration flush.

## Evidence and reproduction

`state-audit.md` records the independent comparison of 3,232 visible color
channels against the retained 2,304-case native configuration matrix, 480
custom-color cases and 32 material cases. Its frozen baseline deliberately
retains eight failures; `state-audit.fix-verification.json` records the two
corrected source rules. That source audit is separate from executable tests.

`static384-v2.json` adds every highlighted/selected/disabled combination across
twelve factories, both appearances and both selection-update flag values. It
also records installed/updated flag values, public updated-configuration
backgrounds, explicit red foregrounds and red foreground/background pairs.
The regression oracle is generated from recorded values, independently of the
production resolver.

`native-runtime.md` records 168 native contact scenarios (9,180 sampled frames),
precise tracking-boundary probes and persistent-menu/metadata checks.
`test-results.md` records the final 1,489-case button suite and seven companion
raster regressions. iOS Simulator and macOS verification is recorded separately
in `verification.json`.

The Simulator Demo and macOS UIKit module build successfully. Cold bundled-only
Metal replay renders 2,338 frames across both appearances, including 90 sampled
frames for each real button press/move/release. Runtime shader-source compilation
stays zero and the pipeline count stays at its 220 startup preparations.
`metal-cold-*.csv.gz` and their logs retain the measurements. This is shader
coverage and integration verification, not a physical-device frame-rate test.

Reproduce the Metal path with `MetalNavigationBenchmark <output.csv>
--button-press --passes 1` (add `--light` for light appearance). For the cold
check, use a new `NXKIT_METAL_CACHE_DIR`, set `NXKIT_METAL_BUNDLED_ONLY=1`, and
point `NXKIT_METAL_BUNDLE_DIR` at the Simulator app's `NXKitMetalShaders` bundle.

`test-matrix.md` documents real NXKit UIWindow touch/press regression coverage,
including drag-out/reentry, scroll takeover, lifecycle cancellation and custom
labels. Native contact captures record public state/action delivery and sampled
presentation-layer geometry; their manifests and raw traces establish what was
observed, rather than identifying undocumented UIKit implementation techniques.

These checks do not establish full optical parity, every platform pointer/menu
presentation, accessibility behavior or physical-device thermal performance.
