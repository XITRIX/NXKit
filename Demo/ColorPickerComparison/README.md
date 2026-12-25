# Color picker comparison

Run the development-only UIKit app on a booted iOS 27 simulator. The script writes its app bundle and delegate log to the working directory. Run it outside the source tree.

```sh
reference="$PWD/Demo/ColorPickerComparison/reference.py"
mkdir -p /tmp/NXKitColorReference
cd /tmp/NXKitColorReference
python3 "$reference" booted
```

Append `--opaque`, `--no-dropper`, `--hdr` or `--popover` to check configuration changes. The device may adapt a popover to a sheet. The reference reports the initial selection, presentation geometry, continuous updates, final updates and close-button callback to `reference.log`.

For comparison, present NXKit's picker from a grouped-background controller with `setSelectedColor(UIColor(51, 204, 102, 166))`. The UIKit fixture uses the same encoded sRGB components and 65% opacity. The four sampling tiles are red, green, blue and black, with 72-point sides at x = 28 + 88i and y = 170. Set the same appearance, geometry and keyboard state. Check the selected tab and saved swatches before recording, as the apps remember them independently.

On the 440 × 956 reference phone in portrait, select Grid and tap (135, 325), switch to Spectrum and tap (275, 377), then switch to Sliders. The selected sRGB values are 7A219E and 0073D7. Drag across several rows, check the last position on release, edit hex, adjust opacity, and test adding, selecting and long-pressing a saved color. The eyedropper should sample the underlying scene rather than the sheet.

## Slider assembly

On iPhone 18 Pro Max, iOS 27.3 (24C5049d), the public picker presents content from a separate ColorPickerUIService. Walking the presenting app's view tree misses those controls. REA inspection of the service's arm64 Mach-O and disassembly, with Objective-C selector references resolved against the same binary, identified the following paths. Addresses below are unslid for that build.

- Service metadata names `_UIColorPickerUIServiceViewController`, `_UIColorPickerContainerViewController`, `_UIColorPickerContentViewController` and Swift types including `ColorPickerView`, `ColorPickerTabPicker`, `ColorSwatchPickerView`, `SpectrumView`, `RGBAView`, `FooterView` and `FavoriteColorPickerView`. These names identify components. They do not establish the exact nesting in the remote view tree.
- The slider path includes `CPSlider`, `ColorSlider`, `ColorPickerUISlider` and its coordinator. At 0x100017bd0 the code loads the UIKit `UISlider` class and allocates an instance. At 0x100017cb4 it passes 120 to `_setSliderStyle:`, calls the configuration builder at 0x100017d60, then sends `_setSliderConfiguration:` at 0x100017cd0. A SwiftUI `UIViewRepresentableContext` supplies the coordinator for the value-changed target (0x100017cf4 through 0x100017d10).
- The builder creates `_UISliderFluidColorConfiguration` with `initWithColors:` and has a variant with locations, ticks, tick behavior and a neutral position. Color style 120 and these selectors are private implementation details. Only this simulator fixture uses them.

### Presentation trace

Run `python3 "$reference" booted --trace-sliders` from the directory above. This replaces the modal example with two local UIKit sliders. The first uses the recovered color setup, the second is a standard slider. Drag their thumbs, then copy the display-link log before relaunching the fixture.

```sh
data=$(xcrun simctl get_app_container booted org.nxkit.ColorPickerReference data)
cp "$data/Documents/sliders.tsv" .
```

Each row begins with elapsed seconds, release flag and touch x/y. Tab-separated view records give class, presentation x/y, width, height and opacity in window coordinates. Inspect the inner track container, since the slider's input frame stays fixed. The color slider hosts `UIKit._UISliderColorVisualElement`, a track with `_UIGradientView` and a separate `_UILiquidLensView` with backdrop, SDF and glass descendants. The default slider uses `UIKit._UISliderGlassVisualElement`.

For 440 × 956 points at 3×, start at x 216, y 217 for color or 337 for default. Hold to 0.55 s, drag to x 316 by 1.2 s, x 355 by 1.6 s, hold to 2 s, then x 417 by 2.6 s. Release at 3.55 s. With `--compact`, start at maximum at x 179 and drag to x 269.33. Selected presentation samples in points follow.

| Slider | Start width | Finger x | Track x | Track width × height | Lens width × height |
| --- | ---: | ---: | ---: | ---: | ---: |
| Color, resting | 316 | 216 | 16 | 316 × 34 | 34 × 34 |
| Color, held | 316 | 216 | 16 | 316 × 34 | 59.5 × 59.5 |
| Color, pulled | 316 | 355 | 19.41 | 322.14 × 33.33 | Flexing |
| Color, pulled | 316 | 417 | 25.50 | 333.13 × 32.12 | 59.5 × 59.5 |
| Color, compact | 180 | 269.33 | 25.50 | 197.12 × 32.12 | 59.5 × 59.5 |
| Default, resting | 316 | 216 | 16 | 316 × 6 | 37 × 24 |
| Default, pulled | 316 | 417 | 19.82 | 322.89 × 2.85 | 57.35 × 37.2 |

The color track at x 417 returned to widths 320.98 and 316.43 at 200 and 400 ms from the start of its rebound. NXKit uses bounded displacement in points after thumb pickup and a separate damped spring fitted to the track motion. The initial gradient and opacity checkerboard come from the picker. The ordinary and color sliders share touch handling and the lens renderer. The reference measures the local configuration separately from real picker interaction screenshots. It does not establish exact shader equivalence or timing on hardware.

### Release

The iOS 27.3 fixture was also run with presentation filter logging on the color slider. At full lift and throughout lowering the backdrop displacement map's input amount was zero. The separate ClearGlass pass still refracts the sample. At about 100 ms from the start of the release animation, the measured Gaussian radius was 3.088 points and the white border measured 1.544 points. The border width followed half the radius during the return, with a slight overshoot before settling at 3 points. The first lift can have a transient displacement.

To check the visible result, use the public picker at 65% opacity with the Sliders panel open. Hold the opacity ring for 0.8 seconds and release in place, then repeat on red and at maximum overdrag. Compare the shrinking ring and checkerboard in a screen recording. NXKit fades the last eighth of its glass response so a clear thumb does not expose a hard cut when the backdrop is removed. This final fade is a portable approximation.

## Sheet interface levels

Run `python3 "$reference" booted --trace-presentation` in dark mode. Rotate
the presented picker to landscape and back. Repeat with `--plain-sheet` and
`--edge-sheet` separately. After each run, read the matching file from
`Documents` in the reference app's data container.

```sh
data=$(xcrun simctl get_app_container booted org.nxkit.ColorPickerReference data)
cat "$data/Documents/picker.txt"   # plain.txt or edge.txt for the other cases
```

On iOS 27.3 the picker and page sheet change their controller and view levels
from elevated (1) to base (0) and back. The edge-attached sheet stays elevated.
The presentation styles and full-screen context flags stay constant in all
three runs. The background column resolves the public system background color
against the controller traits. It does not sample the picker service's pixels.

## Rotation and keyboard

Use the normal modal reference and the matching NXKit fixture. Start in portrait with
sRGB 33CC66 at 65% opacity, light appearance and the software keyboard enabled.
Rotate the open picker to landscape. Select Grid, Spectrum and Sliders in turn,
then scroll upward on empty space beside the editor until the bottom is visible.
Tap hex, press Done and compare the offset with the previous scroll limit. Focus
hex again, rotate to portrait and back without ending editing, then dismiss the
keyboard and return to portrait. Tap the opacity value to check number-pad avoidance.

The iOS 27.3 reference exposed a single segmented control above two sections.
At 844 × 390 points the safe horizontal insets were 47 and the section widths
were 346. At 956 × 440 they were 62 and 387. In both cases the sections were
18 points apart, with 20 points between the safe area and the content.
The larger landscape reference moved the hex field from y 376–412 at rest
to y 224–260 above a 180-point keyboard. These measurements are verification
data. The portable layout uses container bounds, safe areas and the keyboard
guide. Saved swatches persist independently in the two applications.
