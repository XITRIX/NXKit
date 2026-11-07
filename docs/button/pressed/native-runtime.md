# Native UIButton pressed-state investigation

Observed on iPhone Simulator `3F494163-D29F-446D-9379-20EBA1E70C53`, iOS 27.0 build 24A434, 440×956 points at 3×, built with the iOS 27.1 SDK. No physical-device performance claims follow from these recordings.

## Evidence and reproduction

`full-manifest.json` records the exact source hashes and uncompressed trace hashes for 14 successfully completed native XCTest scenarios. `full-PressedReference.m`, `full-PressedUITests.m`, and `full-Cases.json` retain the executed source and inputs; `full-xcodebuild.log.gz` retains the passing test log. The source app links Apple's UIKit, not NXKit. Its window records real XCTest-delivered OS contacts, public control events and state, read-only `_UIFlexInteraction` property values, and model/presentation layer geometry sampled by CADisplayLink. It does not synthesize UITouch inside the app or replace UIKit's animations. Non-JSON runtime objects are serialized as descriptions and nonfinite numbers as null.

The 14 scenarios cover all 12 modern configuration factories in both themes: stationary hold/release, drag outside, drag outside and reenter, cancellation by removal from hierarchy, initially selected hold, changes-selection hold, and disabled hold. There are 9,180 recorded presentation frames and 5,631 logged events. `full-summary.json` contains compact geometry and action summaries; each compressed trace retains the original per-frame data.

REA Evidence `ev_f45faaf60721e766d192e18dc94c4442a0f05e843ae24e7d29956f8f5ca7646d` records an independent execution of the retained-trace analyzer, with its input hash. This receipt analyzes already captured runtime data; it does not claim to have executed the XCTest run. The successful XCTest run itself was captured through the workspace process tool. Earlier REA-wrapped XCTest attempts returned `cleanup_incomplete` and are not represented as successful runtime evidence.

Reproduce the full native recording with:

```sh
python3 Demo/ButtonComparison/capture-pressed.py 3F494163-D29F-446D-9379-20EBA1E70C53 /private/tmp/button-pressed Demo/ButtonComparison/pressed-matrix.json
```

The maintained probe adds focused tracking-boundary and menu scenarios beyond the frozen full-matrix sources. Their inputs are `pressed-boundary-menu.json`.

## Observations

- Every flat factory (`plain`, `gray`, `tinted`, `filled`, and the four adaptive aliases) retains identity transforms on the button and all descendants throughout every recorded scenario. No pressed scale is observed.
- Every glass button's root retains identity. Physical contact animates the shared background `_UIMultiLayer`, which hosts `_UIFlexInteraction`; a stationary 190×48-point material reaches about 1.08866 scale on each axis. Foreground label layers do not acquire an additional transform. This distinguishes native material feedback from scaling the UIButton or its contents.
- Dragging 160 points from center clears `highlighted` and `touchInside` and emits `touchDragExit`; release outside emits `touchUpOutside`, without primary action. Reentry emits `touchDragEnter`, then up-inside and primary action.
- Glass remains interactive and inflated while the contact continues outside, even after `highlighted` becomes false. One representative outside hold settles around scale `(1.0606, 1.1035)` with directional drift. On release it returns through approximately `(1.012, 1.021)` at 150 ms, undershoots near `(0.998, 0.996)` at 350 ms and settles by 650 ms. These are observed samples, not a proposed animation curve or hardware-independent timing guarantee.
- Removing the button during contact emits `touchCancel` with highlighted/tracking false and no subsequent up/primary. The callback's `touchInside` retains the last inside value. Disabled buttons emit no registered control actions.
- Real successful taps invoke up-inside then primary while highlighted is still true in callbacks. Selection toggling has occurred before those callbacks; value-changed is absent. The after-dispatch window sample then sees highlighted false.

## Combined state and custom-color oracle

`static384.json` is the first preserved checkpoint consumed by the C++ test generator. `static384-v2.json` independently repeats 12 factories × 2 themes × 8 state masks × 2 automatically-update-for-selection settings, adding installed/updated flags, public updated-configuration results, red foreground alone and red foreground plus background. Its exact executed source and hashes are `StaticStateReference.m` and `static384-v2-manifest.json`.

Both the original and flipped `automaticallyUpdateForSelection` values survive installation and `updatedConfigurationForButton:`. Flipping this field changes none of the observed colors or fills in these cases. The public updated copy keeps nil base foreground color while resolving its background. This finding applies to the tested modern factories/runtime, not every historical UIKit implementation.

Regular glass selected alone forces white foreground, including with explicit red foreground. Selected plus highlighted instead applies the highlight transform to the configured/default foreground: red alpha .75 in light mode and red with .1 white overlay in dark mode. Disabled states use tertiary-label foreground even with custom colors. The selected accent fill persists in selected+disabled and selected+highlighted combinations.

## Tracking containment

The normal 190×48 matrix brackets ongoing tracking containment between 58⅔ and 74 points beyond a geometric edge. Focused 48×48 plain and glass probes identify a rectangular 70-point expansion: bottom and positive diagonal remain inside at 69⅔, but 70 is outside; the left edge remains inside at -70, but not -70⅓. Both coordinates at 69⅔ outside the positive corner remain inside, excluding a radius-70 distance rule. This matches min-inclusive/max-exclusive rectangle containment. The public `pointInside:withEvent:` result is captured separately from ongoing `touchInside`; initial hit testing must not inherit the ongoing tracking expansion.

The 171×48 and 200×80 plain/glass cases agree. Odd171 width introduces fractional alignment and event pixel quantization, bracketing rather than landing exactly on the negative threshold. The boundary manifest explicitly records that plain171 captured all directional threshold crossings but only two terminal events before the diagnostic timeout. Other five cases capture all three terminal events. This combined suite then failed on an ambiguous menu accessibility query; it is not represented as an aggregate PASS. Its test-source snapshot restores the later one-line menu query correction, as explained in the manifest. The maintained source removes that ready-time timeout because explicit finish and per-contact completion suffice. A separate plain171 confirmation then passes with all three terminal events (327 frames,552 events); its exact sources, log and hash manifest use the confirm- prefix, and its raw data is tracking-plain-171x48-confirm.json.gz. Thus every measured size/style has a complete-contact recording, while the earlier partial trace remains preserved.

## Menu retention

`menu-manifest.json`, `menu-*` source snapshots, `menu-xcodebuild.log.gz`, and `menu-keep-light.json.gz` retain a separate passing native XCTest. A KeepsMenuPresented action runs twice without dismissing the menu. Both callbacks and the subsequent normal Dismiss callback see held=true, highlighted=true, tracking=false, selected=false. The native menu container, platter, menu, list, and cell object identities remain equal and alpha1 across these callbacks. Only the initial control touchDown event is emitted; opening/choosing the menu emits neither touchUpInside nor primary action in this setup. A normal dismissal runs its action while the menu is still held, before dismissal completes.

With changesSelectionAsPrimaryAction enabled, UIKit also replaces the button's displayed title with the selected/default first menu action. The native test distinguishes the menu row from this title; simply querying all buttons by the action label is ambiguous.

## Remaining limits

The recordings establish Simulator behavior and observed material feedback, not iPhone thermal or sustained frame-rate performance. The boundary probe samples bottom, left and positive diagonal and infers the matching rectangular expansion; it does not independently sample every edge or every possible pointer device. Menu retention is tested in light mode with the regular glass button. Press timing and spring samples depend on the captured run and display cadence. No claim is made that UIKit's private material engine is reproduced internally; the observations support sharing the framework's interactive glass implementation rather than adding a second UIButton deformation.

## First-action fallback and menu-copy metadata

A separate public-API-only native probe answers whether the fallback changes UIAction state: **the source actions remain off, while the button's copied first action becomes on**. `menu-metadata.json` captures before installation, after installation before attachment, after attachment/layout, and the next main-queue turn, with changesSelectionAsPrimaryAction false and true. Source and installed menu/action identities are recorded independently.

UIKit copies the menu and its actions in both flag cases. With selection changes enabled and neither source action on, installed Keep is on immediately after assignment, Dismiss remains off, and UIButton.selected remains false. At that point currentTitle is Keep but configuration.title and titleLabel still say Menu. Layout changes the button configuration/titleLabel to Keep; the original configuration title remains Menu. With selection changes disabled both installed action states remain off and the displayed title stays Menu. This is installed-menu normalization, not mutation of the caller's action or button-selected flag.

Native process-capture REA Evidence `ev_d438c648435c9d622151df94caf8d5032c9ebe1fc35a211c0e56430bde5f68c3` completed successfully. Exact source, hashes, and receipt are retained as `MenuMetadataReference.m`, `menu-metadata-manifest.json`, and `menu-metadata-rea.json`. Reproduce with `Demo/ButtonComparison/capture-menu-metadata.py DEVICE OUTPUT_DIRECTORY`.
