# Modern UIButton

The UIKit module's `UIButton` uses `UIButtonConfiguration` for content, layout,
materials and state resolution. It inherits `UIControl`'s action registry,
tracking, touch cancellation and keyboard/controller focus. UIKitCore remains
independent of the styled component.

```cpp
auto configuration = UIButtonConfiguration::filledButtonConfiguration();
configuration.setTitle("Download");
configuration.setSubtitle("Available offline");
configuration.setImage(UIImage::systemImageNamed("arrow.down.circle", 20));
configuration.setImagePadding(8);

auto button = UIButton::buttonWithConfiguration(configuration,
    UIAction("Download", "download", [](const UIAction& action) {
        auto sender = std::dynamic_pointer_cast<UIButton>(action.sender());
        // Start the operation.
    }));
```

Configuration assignment and retrieval use C++ value semantics. Change a copy
and assign it back; mutating the caller's original does not mutate the button.
Images and custom views retain object identity, as UIKit object properties do.
Mutable shadow values are copied with their background configuration.
A nonempty initializer primary action title replaces the configuration's title
when the button lays out, matching UIKit's action/configuration precedence.
Plain and attributed configuration titles have paired getters: setting either
updates both, and setting either to `std::nullopt` clears both. Plain replacement
removes old attributed styling. A frame-initialized button can keep a nil public
configuration while receiving update callbacks.

## Styles and configuration

The modern factories are `plain`, `tinted`, `gray`, `filled`, `borderless`,
`bordered`, `borderedTinted`, `borderedProminent`, `glass`, `prominentGlass`,
`clearGlass` and `prominentClearGlass`, each followed by
`ButtonConfiguration()`. The four glass factories use the shared glass material
and the host's traits, rather than a separate button-only material model.

Configuration includes plain or attributed title/subtitle, directional image
placement, symbol metrics, image/title spacing, content insets, title alignment,
line breaking, activity and menu indicators, base colors and color/text
transformers. Size and corner settings use the UIKit enum names with the
`UIButtonConfiguration` prefix. `background()` provides the modern background
value: color/effect/image/custom view, directional insets, corner, stroke and
shadow. Color transformers receive the preceding color; text transformers
receive the preceding typed attributes.

`UIButtonRole` contains `normal`, `primary`, `cancel` and `destructive`. Selection
is independent of role. `changesSelectionAsPrimaryAction` enables automatic
selection changes for an activation. The configuration preserves
`automaticallyUpdateForSelection` and its native factory default. The measured
iOS 27 resolver applies selected appearance with either value, including when
calling `updatedConfigurationForButton`; NXKit follows that observed behavior.
Neither property replaces the selected state itself.

## State updates and activation

```cpp
button->setConfigurationUpdateHandler([](const std::shared_ptr<UIButton>& button) {
    auto configuration = button->configuration().value();
    configuration.setTitle(button->isSelected() ? "Saved" : "Save");
    button->setConfiguration(configuration);
});
button->setChangesSelectionAsPrimaryAction(true);
```

Configuration invalidations coalesce. The `updateConfiguration()` override runs
before the handler, and configuration assigned by the handler is applied in the
same pass without recursively invoking it. Layout and fitting flush pending
updates. `automaticallyUpdatesConfiguration=false` disables implicit state
updates; `setNeedsUpdateConfiguration()` still requests an explicit update.
Handlers may replace themselves or remove the button from its hierarchy.
Capture application objects weakly where they also own the button.

Native UIKit distinguishes activation from direct primary-event dispatch:

- A completed inside touch changes selection first when configured, then sends
  `touchUpInside` and `primaryActionTriggered`.
- `performPrimaryAction()` and `sendActions(primaryActionTriggered)` dispatch the
  primary action without toggling selection.
- `sendActions(touchUpInside)` follows the button's inside-up dispatch, including
  selection and primary-action behavior, even if disabled. Programmatic dispatch
  is separate from input gating.
- A button selection change does not synthesize `valueChanged`.
- Supplying both inside-up and primary bits explicitly dispatches primary twice,
  matching UIKit's two routes; selection still changes only once.

Ordinary controls inherit the scroll view's cancellation policy. A scroll view
can delay button admission, and can cancel admitted tracking through
`touchesShouldCancelInContentView`. The Demo's selectable list rows use an
explicit list-specific policy. A button does not install a second independent
recognizer that bypasses those rules.

Touch feedback does not add a scale transform to any button style. Glass
factories install the shared interactive material, which deforms its background
and enclosed content together without changing view layout. An explicitly
configured glass effect retains its own interactive setting. Movement and
release resume a settled material's spring; a stationary held button does not
keep an animation display link running. Pointer scaling explicitly requested
through a pointer effect remains separate from press behavior.

Combined selection/highlight/disabled colors follow the promoted treatment:
selected plain and gray use tinted rules; selected tinted uses filled rules.
Disabled foreground takes precedence. Selected regular glass has a white
foreground at rest and uses its label/custom foreground when highlighted.
Native state evidence and routed regressions: `docs/button/pressed/README.md`.

`menu` attaches a portable `UIMenu`/`UIAction` hierarchy. Holding opens a secondary
menu; `showsMenuAsPrimaryAction` opens it as the primary interaction. `isHeld`
tracks the presentation, and `menuActionTriggered` is separate from an ordinary
primary action. Hidden/disabled/destructive actions, nested menus and selected
actions are represented in the presentation. A menu action receives the owning
button as sender. With automatic selection enabled, the chosen title/image
replaces the button content after the action runs; the action observes the old
title and held state. Removing the button dismisses presentation.
If an attached selection menu already contains an on-state action, the next
configuration update initializes the button's title/image from that action.
Menu assignment copies the menu/action tree. A primary selection menu without
an on-state action selects its first installed action; original action values
stay unchanged. Current title/image inspection reflects that choice before
layout, while the configuration and label update during the normal flush.
Mutate the installed actions returned by `menu()` when updating menu state.
`keepsMenuPresented` refreshes existing rows without replacing the overlay or
resetting its scroll position. The owner stays held and highlighted until
dismissal; application dismissal/replacement inside a callback is respected.

Pointer interaction is opt-in through `setPointerInteractionEnabled`, or by
installing a `pointerStyleProvider`. Mouse/trackpad hover follows a separate
`UIHoverEvent` stream and never synthesizes a touch or activation. The provider
receives the live button, suggested effect and shape; it may return a hover,
highlight/lift, rounded shape, beam, hidden or system pointer description. Preview
view references are weak and do not reparent the original content. Disabling,
leaving or removing a button clears its hover presentation. Custom pointer paths
and accessories remain outside the implemented portable pointer subset.

## Arbitrary UIView labels

```cpp
auto button = UIButton::buttonWithConfiguration(
    UIButtonConfiguration::filledButtonConfiguration());
button->setContentProvider([](const std::shared_ptr<UIButton>& button) {
    return new_shared<MyPackageLabel>(button->isSelected());
});
button->addAction(UIAction("Track", [] { /* activate */ }),
                  UIControlEvent::primaryActionTriggered);
```

`contentProvider` and `contentView` are explicit portable extensions, not Apple
UIButton selectors. The provider receives the button during configuration
updates and may reuse its existing UIView or return a new one. A custom label
can be used with **any** configured style; assigning a provider does not change
the selected style. It replaces the standard title/image/subtitle arrangement while keeping
the button's background, focus, highlight, enablement, selection, activation and
scroll arbitration. Its `sizeThatFits()` supplies the fitting size; the normal
button insets and alignment still apply. Set the provider to `nullptr` to restore
the configured labels. `setContentView` is a convenience for a retained label
view and clears a previous provider.

The complete custom subtree is decorative: the button owns hit testing even
when a nested ordinary UIView has interaction enabled. Interactive accessories
inside the label are therefore not independent controls. Put separately
interactive accessories beside the button instead. This corresponds to using a
custom SwiftUI Button label, rather than nesting unrelated buttons.

Attributed text uses `NSAttributedString` with typed `UITextAttributes`; ranges
are UTF-8 byte ranges, unlike Foundation's UTF-16 ranges. Symbol configuration
supports point size, weight and scale. The original NXKit `text`, `image` and
`applyStyle` conveniences remain adapters to configuration. New code should use
configuration rather than the old per-state title/image/edge-inset APIs; those
legacy counterparts are deliberately not expanded.

## Reference and verification

The public API target is Apple's
[UIButton](https://developer.apple.com/documentation/uikit/uibutton),
[UIButton.Configuration](https://developer.apple.com/documentation/uikit/uibutton/configuration-swift.struct),
and [UIBackgroundConfiguration](https://developer.apple.com/documentation/uikit/uibackgroundconfiguration).
The repository's `Demo/ButtonComparison` native harness records an iOS 27.0 (24A434)
matrix compiled with the 27.1 SDK of 12 factories × 2 appearances × 4 sizes × 6 content arrangements × 4
states (2,304 cases), role/corner resolution, configuration-update ordering and
explicit activation behavior. Native appearance measurements are evidence for
portable behavior; they do not imply pixel-identical font or platform services.
The retained inputs and the separate OS-delivered tap replay are documented in
[the native UIButton investigation](../button/native/README.md).
The matched style galleries use the same 440×956 point canvas and true 3×
1320×2868 pixel density. The portable raster entry point is
`ButtonTests --render <directory>` (`NXKitButtonTests` on the normal build).
The retained [matched comparison](../button/implementation/GALLERY.md) includes
the actual portable captures, reproducible RGB measurements and remaining
optical differences.

`UIKit/tests/UIButtonTests.cpp` exercises configuration copies, all factory/size
combinations, native empty-content geometry and font defaults, attributed content,
image placement, update ordering/reentrancy, routed standalone and scroll touches,
automatic selection, disabled programmatic dispatch and custom label ownership.
The routed menu regression also verifies action filtering, sender, held/title
callback ordering, selected-content updates and removal cleanup.
Pointer regressions route entry, paused contact, leave, custom provider changes,
disable/re-enable and removal through the window. Content-provider regressions
verify state updates, view reuse/replacement and restoring the configured label.
The verified raster suite passes 172 button cases, 65 label/configuration cases,
40 Demo routing cases and the hover and text-rendering regressions. Native
symbol geometry uses the host framework's alignment metadata: UIKit at 3× and
AppKit may legitimately report different symbol alignment rectangles. The iOS
regression keeps the exact captured UIKit dimensions.

The fullscreen Demo adds **System UI elements → Button**, beside Slider and
Switch. Its live settings cover all 12 factories, sizes,
corners, roles, enabled/selected/toggle states, content placement/spacing, activity,
colors, custom label providers, pointer effects, menus and configuration updates; counters expose activation and
touch delivery.

Platform accessibility and operating-system service integration remain bounded
by the existing Core bridges. This component does not add Objective-C runtime
reflection, an Auto Layout implementation, platform storyboards, unsupported
symbol palette/font-descriptor infrastructure or UIKit-only platform shells.
See `UIKIT_API_PROGRESS.md` for the verified compatibility status and remaining
platform integration scope.
