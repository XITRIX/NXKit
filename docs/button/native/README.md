# Native modern UIButton oracle

Captured 2026-11-07 using the iOS 27.1 SDK, on Simulator runtime **27.0 (24A434)**, iPhone at **3×**. SDK and runtime versions are intentionally distinguished. Research uses public configuration properties and real UIKit controls; production NXKit does not call these probes.

## Evidence

- `configuration.json.gz` is the unmodified JSON result of the current `Demo/ButtonComparison/NativeButtonReference.m`, with its captured source retained here. `configuration-manifest.json` records source, trace, and SDK header SHA-256 hashes.
- REA controlled replay **ev_8de68e824bae61c0d80537e05d1a0850355f970bbac985b461c82c6bfdedb344** exited successfully. `configuration-rea.json` retains the receipt, including truncation and environment limitations.
- Configuration coverage: 2,304 layout/state cases (12 factories × two actual appearance traits × four sizes × six content arrangements × four states), 144 corner cases, 96 role cases, 480 custom-color cases, nine action-title precedence cases, eight combined-event cases, 12 single-event action cases, and one configuration-update sequence.
- `touch.json.gz` contains eight real XCUITest-delivered OS taps across four button constructions, followed by two menu choices. `touch-manifest.json` hashes source and result. The XCTest completed with **zero failures** in 22.754 seconds. The enclosing REA capture returned `cleanup_incomplete`, with no successful Evidence ID; this failure is retained in `touch-rea-failure.json`. These observations therefore rely on the retained native XCTest trace and test log rather than a claimed successful REA execution receipt.
- `configuration-v2*` is the preceding explicit-trait capture, **ev_8b3c6a098eeece4e3411b4c4d0b58f38a403012508ac9c116697a3d6d457270c**. An earlier preliminary controller-only appearance override did not propagate synchronously, so its color readings were discarded. Current rows include `actualStyle`, verified to match requested modes 1/2 throughout.
- `gallery-light.png` and `gallery-dark.png` are full native screenshots, **1320 × 2868 pixels**, at **440 × 956 points, 3×**. The app records safeTop 62 and first row start 94. `gallery-manifest.json` gives exact button/layout formulas and hashes. Successful replay: **ev_6c28065163517193bd6a007d3349d411aefe1d750344da3b5790836e257e6ee8**. Static state setters establish appearance, not animation fidelity or input performance.
- `semantics.json`, its manifest and REA receipt retain a bounded follow-up on pointer defaults, title counterparts and updated-copy behavior: **ev_55db66d3214a251748ee380f2d2e205184a980c90018bd3006823287da590086**.
- `color-transformers.json`, its manifest and receipt retain 16 input/appearance cases for the three system color transformers: **ev_d1dec097f09a3bdb6fcde607c0078c8dacce69c6ea8dee33644477703b4b6cac**.
- `image-geometry-v2.json.gz` retains 396 image/configuration/size/content cases, 32 alignment cases, five primary-action-attribute cases, and two image-metadata-copy cases. Successful replay: **ev_59d42546e0cab829fd72c8331a6063b917d451a63da5e5f38b5b80fe3a0e7e34**. Source snapshots and manifests distinguish the initial geometry capture from this extended one.
- `glass-state.json.gz` and `glass-state-summary.json` retain 32 read-only native material/filter inspections: **ev_a31629e0e5bb014585d29b938f9f5431c8dabf170813c3f31dac79f9cb449d21**. Eight targeted custom-background/combined-state cases are in `glass-state-extras.json`: **ev_f1fe6223097ba0a49c113fc7e159f42961201798c8b680d61704802b83340ae2**. No private setter or filter mutation was invoked.
- `symbol-density.json` and its manifest/receipt retain a headless density probe: **ev_f66c2c7854d848620fae79ca542826e08bf1dbe072359021ba4490e47c4cbe9d**. Native glyph creation was tested through ambient-trait context, explicit image-configuration traits, and compatible-image creation followed by applying the symbol configuration, at 1×/2×/3×.

## Observed defaults and sizing

All twelve factories are present: plain, tinted, gray, filled, borderless, bordered, borderedTinted, borderedProminent, glass, prominentGlass, clearGlass, prominentClearGlass. On this iPhone, the four Mac-adaptive factories reproduce plain/gray/tinted/filled respectively.

Factory defaults are medium size, contentInsets `{7,12,7,12}`, imagePadding `0`, titlePadding `1`, imagePlacement leading, titleAlignment automatic, both line breaks word wrapping, and indicator automatic. Non-glass corner style is dynamic; all four glass factories use capsule. `automaticallyUpdateForSelection` defaults true for plain/tinted/gray and their three adaptive equivalents, false for filled/borderedProminent and all four glass factories. Public factory background configuration is initially clear, with a clear one-point stroke; this value alone does not describe the rendered glass material.

| Size | Insets top/leading/bottom/trailing | Title / subtitle points | `Button` intrinsic size at 3× |
| --- | --- | --- | --- |
| Medium | 7 / 12 / 7 / 12 | 17 / 13 | 75 × 34⅓ |
| Small | 5 / 10 / 5 / 10 | 15 / 12 | 65⅔ × 28 |
| Mini | 5 / 10 / 5 / 10 | 15 / 12 | 65⅔ × 28 |
| Large | 15 / 20 / 15 / 20 | 17 / 13 | 91 × 50⅓ |

The normal title uses the short-body font. Primary role uses emphasized short-body; normal, cancel, and destructive roles use ordinary short-body in this standalone context. Destructive role did **not** independently change the default foreground to red. Sizes derive from actual text/image metrics and insets; these measurements are comparison fixtures, not hardcoded component bounds.

## Observed state/color resolution

Light normal plain/tinted/filled use the accent as expected; gray uses label with secondary-system-fill. Highlighted light foreground uses 0.75 alpha. Tinted background uses accent alpha .18, highlighted .117. Filled highlighted background multiplies alpha by .75. Gray highlighted background is tertiary-system-fill (.12).

Dark plain highlight blends foreground toward white by .20; tinted does so by .10. Tinted background uses accent alpha .25, highlighted .175. Filled highlight blends background toward white by .20 while foreground alpha becomes .75. Gray normal fill alpha is .32; highlight composites .05 white over it. Disabled foreground resolves to tertiaryLabel for every factory, including explicit baseForegroundColor. Disabled gray/tinted/filled backgrounds resolve to tertiarySystemFill unless a UIBackgroundConfiguration override supplies its own color.

Selected plain/gray use accent foreground with tinted background (.18 light/.25 dark); selected tinted uses white foreground and full accent background. Filled remains filled. Regular glass uses label normally and white-on-accent when selected. Prominent glass uses white normally. Both clearGlass and prominentClearGlass use label foreground in this runtime. Public background values of glass styles do not expose all material tint rendering.

Base foreground and background are independent. Custom baseForegroundColor changes normal/highlight/selected plain, gray, tinted and filled foregrounds, but disabled still uses tertiaryLabel. A custom gray baseBackgroundColor is used at full alpha normally, multiplied by .75 for highlight/disabled, and by the tinted alpha when selected. Custom tinted/filled baseBackgroundColor is still replaced by tertiarySystemFill when disabled. Explicit `background.backgroundColor` bypasses these style/state fill adjustments, and a background color transformer receives the final say: purple/orange stayed unchanged through all four states in the probe.

These are observations from this runtime, not universal constants for all UIKit versions, macOS idiom, accessibility contrast, Dynamic Type or button roles inside system containers.

The system grayscale transformer preserves alpha and produces gray .4984399236 for red, .8624813685 for green, .2978929308 for blue, and .6651850846 for a .4 gray input. These measurements fit sRGB encoding of `.2126*r + .7152*g + .0722*b` from the provided components. MonochromeTint replaces every tested input, including its alpha, with secondaryLabel (alpha .6); PreferredTint leaves every input unchanged on this system without a user accent override. This is an empirical mapping from the tested UIKit color representations, not proof of its internal implementation for every color space.

## Image geometry and alignment

UIButton uses an image's **alignment rect**, rather than its full raster frame, for intrinsic content sizing. A 40 × 40 raster with insets `{5,3,5,3}` has a 34 × 30 alignment rect; a medium image-only button fits 58 × 44, while its imageView frame is `{9,2,40,40}`. An ordinary 40 × 40 raster fits 64 × 54. Adding a baseline offset to that raster did not alter button geometry.

The button's imageView supplies a preferred **large symbol scale**, plus a size-appropriate text style, as fallback configuration. Explicit configuration on the source image wins over this preferred configuration. A source with no explicit point size follows the button's preferred point size; a source explicitly sized at 17 points remains at that size even if the button's preferredSymbolConfiguration requests 24 or 40.

At medium size, an unconfigured star.fill source image reports 22 × 20⅔, but the imageView renders its large-scale variant in a 28 × 26⅔ frame. The resolved imageView alignment insets are `{3⅔,0,2⅔,0}` and its intrinsic content size is 28 × 20⅓. Consequently the button fits 52 × 34⅓, rather than 52 × 40⅔. This is not a clamp to the title's height: explicit 10/24/40/80-point symbols produce progressively different alignment heights and intrinsic sizes.

The fixture records imageView frame, alignment rect, alignment insets and intrinsic size directly. Its `effectiveImage` field additionally records an explicit `imageByApplyingSymbolConfiguration(imageView.preferredSymbolConfiguration)` call. That explicit call overwrites source settings and therefore is **not** the actual imageView resolution when the source already specifies a conflicting point size. Consumers should use the directly measured imageView fields for those cases.

Lookup density affects native glyph metrics before raster rendering. For a 17-point regular large-scale star, 1× lookup produces size 28 × 27, alignment insets `{4,0,3,0}`, and alignment height 20; 2× lookup produces size 28 × 27 and insets `{4.5,0,2.5,0}`, again height 20. At 3×, size is 28 × 26⅔ and insets `{3⅔,0,2⅔,0}`, yielding alignment height 20⅓. Explicit image-configuration traits and a performAsCurrentTraitCollection scope produce the same measurements. Consequently setting only UIGraphicsImageRenderer's output scale cannot correct glyph metrics resolved under the wrong lookup density; the lookup configuration must carry the intended scale too. This console process happened to start at native ambient scale 3, while explicit scale 1 reproduced the headless regression exactly.

Automatic title alignment follows placement: leading image → leading title/subtitle edges; trailing image → trailing edges; top/bottom image → centered text. Explicit title alignment overrides this rule.

Applying a new symbol point size to an image with custom alignment insets reset those insets to native symbol metrics, but preserved its explicit baseline offset in this runtime. Applying a symbol configuration to a raster image returned a nonnil raster retaining both custom alignment and baseline metadata. These observations are narrower than the SDK's broad layout-reset comment and are retained verbatim as runtime evidence.

## Glass material state

Native buttons use `_UISystemBackgroundView` and a material-backed layer branch, rather than a UIVisualEffectView subview. The branch contains CABackdropLayer/CASDFLayer, and the applied material is visible through the background configuration's `_material` reference. The capture reads metadata and applied filter values; private types do not become production API.

Regular glass has no extra fill in normal/highlighted/disabled states. Selected regular glass uses a full accent **background fill**, with no material tint. Selected+disabled retains that fill while the foreground becomes tertiaryLabel. The regular glassBackground filter profile itself is unchanged by these authored state flags.

Prominent glass uses accent material tint normally, including highlighted and selected states. Disabled prominent glass substitutes neutral tint: light RGB .5241820812 / alpha .45; dark RGB .5503104329 / alpha .35. This tint is separate from an opaque background fill.

Prominent clear glass uses neutral material tint: secondarySystemFill normally/selected, tertiarySystemFill when disabled, and gray highlight treatment when highlighted. In light appearance these gray tint alphas are .16 normally and .12 highlighted/disabled. In dark appearance they are .32 normally, .354 highlighted (a .05-white source-over blend), and .24 disabled. A custom baseBackgroundColor replaces the neutral material tint: green remains alpha 1 normally, becomes alpha .75 for light highlight and both disabled cases, and blends .05 toward white for dark highlight. Clear glass without prominence has no material tint in these cases.

Decoded captures contain three distinct glassBackground parameter sets: regular light, regular dark, and a common clear profile for both appearances. Within each material family, authored state flags did not alter that filter profile; tint, fill and foreground matrix treatments supply the differences. This does not establish physical touch deformation timing.

Reproduce the data-only extraction with `python3 Demo/ButtonComparison/analyze-glass-states.py docs/button/native/glass-state.json.gz /tmp/button-glass-summary.json`. The decoder reads plist references as data and never unarchives native classes.

## Observed update and action ordering

- `updateConfiguration` override runs before `configurationUpdateHandler`. Repeated `setNeedsUpdateConfiguration` requests coalesce at layout. The callback sees the current selected/highlighted/enabled state.
- Nonempty primary-action title replaces configuration title during configuration/layout, including a previously nonempty configuration title. Before the first update, the getter may still return the supplied configuration title. Empty or absent action titles do not replace it.
- Real OS taps toggle selected **before** touchUpInside, then dispatch primaryActionTriggered. Handlers still observe highlighted true. No valueChanged action is synthesized. Factory action runs before subsequently added primary handlers.
- Programmatic `performPrimaryAction` and `sendActions(primaryActionTriggered)` dispatch primary without toggling selection. `sendActions(touchUpInside)` toggles once and dispatches touchUpInside followed by primary. These programmatic methods dispatch even when disabled.
- Sending the combined touchUpInside|primary mask dispatches primary twice, with only one selection toggle. AllEvents dispatches touchUpInside, its synthesized primary, valueChanged, then explicit primary. This behavior is intentionally distinguished from a physical tap.
- A primary selection menu initially reflects the on-state action. A menu action handler observes held true and the **previous** title; the configuration updates to the newly selected title after its handler. Button selected remains false. No ordinary primary action was emitted by choosing the menu option.
- Setting title synthesizes an attributedTitle with the same string; setting attributedTitle updates title. Clearing either clears both. Subtitle/attributedSubtitle follow the same rule.
- `updatedConfigurationForButton` retains nil base colors while returning resolved background colors. The returned copy preserves the distinction between derived and customized values: gray/tinted/filled normal → disabled → normal updated-copy chains restore their original style backgrounds. Assigning the derived fill back through an ordinary public customization setter would lose that distinction.
- Configured button factories produce system button type. Pointer interaction defaults **false** for all twelve styles, ordinary new/custom buttons and system buttons. A nonnil pointerStyleProvider enables it; clearing the provider leaves it enabled. A configuration update handler on a newly constructed button leaves the public configuration nil, even after layout in this probe, despite switching its internal update behavior.
- A primaryAction's disabled/destructive attributes and on/mixed menu state did not independently alter the button's enabled/selected/role values after layout. All tested buttons remained enabled, unselected and normal-role; title was copied as usual.

## Public modern API audit

SDK header hashes are in the manifest; Apple’s [UIButton](https://developer.apple.com/documentation/uikit/uibutton) and [UIButton.Configuration](https://developer.apple.com/documentation/uikit/uibutton/configuration-swift.struct) remain the API authority.

Portable modern UIButton surface: configuration factories/initializer, configuration getter/setter, setNeedsUpdateConfiguration/updateConfiguration/handler, automaticallyUpdatesConfiguration, role, changesSelectionAsPrimaryAction, titleLabel/imageView/subtitleLabel inspection, and inherited UIControl states/actions. Configurations cover background, cornerStyle/buttonSize/macIdiomStyle, base colors, image and symbol configuration/transition, title/subtitle plus attributed variants/transformers/line breaks, activity indicator, popup indicator, directional insets/default reset, placement/padding/alignment and selection updates.

Pointer APIs have useful portable meaning (mouse hover and rendering), so a real input path is preferable to inert booleans. Native UIPointerEffect/UIPointerShape structures are platform presentation details, not source-compatible C++ obligations. Menus likewise need a working portable menu path before exposing menu properties as usable. NSCoder/NSCoding, Objective-C selector target/action factories, system pointer cursor integration, Pencil hover telemetry, spring-loading drag sessions, secure-coding machinery, native context-menu shell and platform accessibility bridges remain distinct host/framework integrations. Old per-state title/image setters, legacy content/title/image insets, and deprecated highlight/image-adjustment properties were intentionally not the implementation target.

## Remaining boundaries

The matrix establishes public state, geometry, typography selection, resolved colors and dispatch. It does not establish Dynamic Type metrics, RTL mirroring, pointer shape behavior, all menu nesting/order variations, symbol animation fidelity, or every glass animation frame. Custom arbitrary UIView labels have no direct UIKit UIButton.Configuration equivalent and must be documented as a portable extension, with the same real UIControl event/scroll rules tested separately.
