# UIKit tvOS focus reference

The reference uses native `UITabBarController`, `UICollectionView`, `UIButton`,
and `UIMenu`. It has a scrollable grid in each tab and a menu with an ordinary
row, a disabled row, a submenu with a checked option, and a destructive row.
The XCUITest drives a simulated Siri Remote and saves a screenshot and the
reported focus for every step.

## Run UIKit

From the NXKit root, choose an Apple TV 4K (1080p) simulator with tvOS 27.0.
Pass its device identifier as `TVOS_DEVICE`.

```sh
xcodegen generate --spec Demo/FocusComparison/project.yml --project /tmp/nxkit-focus-reference
xcodebuild -project /tmp/nxkit-focus-reference/FocusReference.xcodeproj \
  -scheme FocusReference -destination "platform=tvOS Simulator,id=$TVOS_DEVICE" \
  -parallel-testing-enabled NO -resultBundlePath /tmp/nxkit-focus-native.xcresult test
xcrun xcresulttool export attachments --path /tmp/nxkit-focus-native.xcresult \
  --output-path /tmp/nxkit-focus-native
```

The attachment manifest maps each image and the focus trace to a numbered
input step. Use a fresh result path for each run.

## Run NXKit

Configure `Demo/GlassComparison/RasterTests` with a matching raster Skia
archive as described in the NXKit development guide. Build `UIKitTabTests`
and pass an output directory to its focus replay.

```sh
cmake --build "$NXKIT_RASTER_BUILD" --target UIKitTabTests
"$NXKIT_RASTER_BUILD/UIKitTabTests" --focus-reference /tmp/nxkit-focus-portable
```

The NXKit replay uses the same content and 1920 × 1080 viewport. It routes
Select, Back, and directional input through SDL gamepad events and saves
numbered PPMs. NXKit uses its bottom glass tab bar. Up enters content, and
the replay requests tab-bar focus to exercise Confirm entry independently.
The final two steps exercise the additional L/R actions and restoration of
the last grid item. Menus use NXKit’s standard appearance and geometry.

The captures show settled states. The native reference can be used to
compare focus transitions even though the two component layouts differ.
