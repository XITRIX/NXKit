# UIViewController presentation comparison

Open **System UI elements → Presentation** in the NXKit Demo. Pick a preset,
then tap either Present in the preview or Present in the navigation bar.
The UIKit reference and the direct-launch NXKit screen share the same scene
matrix, panel content, sizes and controls. [PresentationCases.def](PresentationCases.def)

The matrix covers automatic, full screen, page and form sheets, current and
over-current context, over-full-screen, adaptive and anchored popovers, and a
custom presentation controller. Sheet presets cover medium, large and custom
detents, the grabber, undimmed background, dismissal lock and scroll expansion.
The zoom group crosses full-screen, sheet and popover presentations with body
and navigation bar button sources.
`testNativeAnchoredPopoverOrigins` and `testNXKitAnchoredPopoverOrigins`
cover both anchor types with the default transition.

## Build and run

Generate the reference project from the NXKit checkout.

```sh
python3 Demo/PresentationComparison/build-reference.py /tmp/nxkit-presentation
```

Build and install an iOS Simulator build of the NXKit Demo on the same
simulator. The paired test runner launches the installed Demo by bundle ID.
Use an iOS 27 or later runtime. Supply the actual simulator UUID in `device`.

```sh
xcodebuild -project /tmp/nxkit-presentation/Interaction.xcodeproj \
  -scheme Interaction -destination "platform=iOS Simulator,id=$device" \
  -parallel-testing-enabled NO -resultBundlePath /tmp/presentation.xcresult test
```

Run selected tests using, for example,
`-only-testing:InteractionUITests/PresentationReferenceUITests/testNativePullToDismiss`
or the paired `testNXKitPullToDismiss`. The pull tests exercise a short
cancelled drag, a committed dismissal, and a drag against a locked sheet. The
detent tests drag from the grabber to expand the sheet, then drag down in
its body to restore the medium detent. The native medium preset uses the
system sheet material. Presentation and dismissal screenshots are attached
beside the interaction screenshots.

To launch the Demo directly into a preset, pass
`SIMCTL_CHILD_NXKIT_PRESENTATION_COMPARISON=1` and
`SIMCTL_CHILD_NXKIT_PRESENTATION_CASE=zoomSheet` to `xcrun simctl launch`.
Set `SIMCTL_CHILD_NXKIT_PRESENTATION_DARK=1` on either build for a dark
reference. The native app uses the same preset variable.

## Inspect the frames

Record each test group with `xcrun simctl io "$device" recordVideo capture.mp4`.
Keep the source video timestamps. Variable frame rate recordings can contain a
long sample interval during a renderer stall. A constant-frame-rate conversion
would insert duplicate frames into that interval.

Use the supplied script with FFmpeg and NumPy to measure the shared pink
panel marker in recorded frames or in the screenshots exported by
`xcrun xcresulttool export attachments`.

```sh
python3 Demo/PresentationComparison/analyze-frames.py capture.mp4 frames.csv
python3 Demo/PresentationComparison/analyze-frames.py exported-attachments stills.csv
```

The marker gives the content scale and viewport position. Review the
presentation outline, shadow, and backdrop separately in the frames. A
matching marker bounds does not establish a pixel match for the chrome.

Use `compare-traces.py` with the two CSV files, the start timestamp of the
same visible event in each recording, and a `--duration`. It matches recorded
frames by relative presentation time and leaves rows unmatched when the nearest
frame is more than one 60 Hz interval away. Record which event you aligned
before interpreting the frame deltas.

### Card elevation and body gestures

`testNativeInterfaceLevels` reports active controller and root view levels.
It also records resolved UIKit color values for base and elevated levels in
both appearances and contrast settings. The simulator log entries begin with
`NXKit interface palette`. The dark card tests compare the native swatch's
resolved semantic value with the pixel in NXKit's opaque swatch. UIKit
composites its native sheet material over the screenshot colors.

The card body pull tests exercise a large-only sheet, a large sheet that can
settle at medium, and a medium sheet that can be pulled away. The scroll
handoff tests compare expansion from content and the opt-out. The focused
shared tests additionally verify a continuous drag from an already scrolled
offset and the card's live height below its smallest detent.
