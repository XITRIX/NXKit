# Menu and Glass transition comparison

The native UIKit reference and the NXKit Demo open the same two-, four-, and six-action menus from three trailing navigation items. The screen also includes a standalone Glass menu button and a Glass view controller presented through a zoom source provider. By default the three bar items share a Glass platter. Set `NXKIT_MENU_SEPARATE=1` to give each item an independent capsule.

Use iOS 27 or later for native reference recordings. The recorded baseline uses iPhone 17 Pro, iOS 27.0 build `24A434`, and Light appearance for both apps.

## Menu content and interaction

The comparison apps both accept `NXKIT_MENU_CASE` with `text`, `icons`,
`states`, `nested`, `loading`, `small`, `medium`, or `scroll`. Each preset
uses the same trailing button and action labels. Set `NXKIT_MENU_DARK=1`
for Dark appearance. The loading case resolves after three seconds.

Use the `testNativeGallery` and `testPortableGallery` tests to capture each
preset, the expanded submenu, the pending and resolved deferred state, and
the scrolled menu. The tests with a `Dark` suffix repeat the gallery in Dark
appearance. `testNativeTapAndPan` and `testPortableTapAndPan` exercise a
disabled tap, a kept action, a drag off the panel, a drag between enabled
rows, and a continuous drag from the source button. Run the tests on the
same iPhone 18 Pro simulator in portrait. Export the PNG attachments using
`xcrun xcresulttool export attachments` and compare the results by attachment
name. Record the gesture tests with `simctl io recordVideo` to retain the
original presentation timestamps.

`testNativeGlassPullDark` and `testPortableGlassPullDark` record matched
off-center holds and drags on two regular glass panels and on navigation
and standalone menus. The two apps use the same dark gray backdrop. Use
the recording to inspect contact-light falloff, pane edges, and
row-highlight movement between the settled PNG attachments.

`testNativeLongMenuPullDark` and `testPortableLongMenuPullDark` keep an
eight-row menu open for four vertical pulls. The releases are 141, 266,
421, and 652 points from the same start. The last two drag beyond the
resting pane. Capture the held gesture on video to compare the pane edges
and row transitions.

`testNativeOutsideMenuPan` and `testPortableOutsideMenuPan` check an
outside tap over a button, then a drag from the same point. The tap closes
the menu. The drag closes it and scrolls the striped view underneath. The
button action stays inactive for both contacts.

`testNativeMenuEdgeBounce` and `testPortableMenuEdgeBounce` capture a
160-point outward drag at each edge of the 30-item menu. Record both runs
to see the held stretch and return. The screenshot attachments show the
resting rows before and after each pull.

In the regular NXKit Demo, open **System UI elements → Menu** to choose a
preset interactively and change element size, symbols, heading, opening
gesture, ordering, selection, and deferred reload behavior.

## Run the sample

For the NXKit Demo, set `NXKIT_MENU_COMPARISON=1` in the launch environment. On Simulator, pass environment variables to the app through `SIMCTL_CHILD_` keys.

```sh
xcrun simctl ui booted appearance light
xcrun simctl install booted Demo/build/ios-sim-ninja/ThorVGApp.app
SIMCTL_CHILD_NXKIT_MENU_COMPARISON=1 xcrun simctl launch booted ru.xitrix.skiatest
```

Generate the native app and XCUITest project with the existing UIKit capture project generator.

```sh
python3 Demo/MenuComparison/build-reference.py /tmp/nxkit-menu-reference
xcodebuild -project /tmp/nxkit-menu-reference/Interaction.xcodeproj \
  -scheme Interaction -destination 'platform=iOS Simulator,id=DEVICE' \
  -derivedDataPath /tmp/nxkit-menu-reference/build \
  -parallel-testing-enabled NO \
  -only-testing:InteractionUITests/MenuReferenceUITests/testNativeSharedBackground test
```

`testNativeSeparateButtons` exercises the separate capsules. `testNativeSharedTwoActionMotion` repeats the small shared menu so a warm capture can replace an opening with dropped frames. The two `testPortable…` cases require the NXKit app installed on an iPhone 17 Pro simulator in portrait. They drive the SDL surface by coordinates and save a screenshot for each presentation. Record either run with `xcrun simctl io DEVICE recordVideo --codec=h264 output.mp4`, then use `analyze-frames.py` to inspect the recorded frames without resampling the video.

## Use the transition

The sample sets its source view provider on the destination controller. The provider receives the zoomed and source controllers each time it is evaluated, so applications can resolve a new source view after a list reload or a layout change.

```cpp
detail->setPreferredTransition(UIViewController::Transition::zoom(
    [source = std::weak_ptr<UIView>(button)](const auto&) {
        return source.lock();
    }));
present(detail, true);
```

Applications mounting their own views can use `UIGlassMorphTransition::animate` with attached Glass surfaces or their wrappers. Callers own the view hierarchy and remove the destination after the reverse animation completes. If a wrapper has several surfaces, supply the specific Glass view directly to choose its geometry. A missing source uses the built-in controller transition fallback.

[Frame measurements and implementation notes](../../docs/menu/README.md)
