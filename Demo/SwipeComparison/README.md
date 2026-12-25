# Collection list swipe comparison

The native target is an independent Objective-C UIKit app. The NXKit scene
uses the same portrait geometry and renders a black marker in each cell.
The marker gives the horizontal movement of the row independently of text
metrics. Neither app calls into the other. The History test uses three
isolated entries, including a wrapping title.

From the ReManga-NXKit root, choose a booted iPhone 18 Pro Max on iOS 27.3
in light appearance (440 × 956 points, 3×). The script uses Xcode, FFmpeg
and Python with Pillow. The generated Xcode project stays under the output
directory. Its scheme is Interaction. A native-only run needs only the
first capture command and no Skia or NXKit build.

```sh
sample=ThirdParty/NXKit/Demo/SwipeComparison
out=build/swipe/capture
python3 "$sample/capture.py" "$device" Native "$out"
python3 "$sample/capture.py" "$device" NativeSymbols "$out"

# Use an existing configured simulator build with matching Skia libraries.
cmake -S . -B build/simulator -DREMANGA_SWIPE_COMPARISON=ON
scripts/build.sh simulator
xcrun simctl install "$device" build/simulator/ReManga.app
for variant in Portable PortableSymbols History; do
  python3 "$sample/capture.py" "$device" "$variant" "$out"
done
python3 "$sample/compare.py" "$out/Native.mp4" "$out/Portable.mp4" "$out/results"
python3 "$sample/compare.py" "$out/NativeSymbols.mp4" "$out/PortableSymbols.mp4" "$out/results/symbols"
python3 "$sample/symbols.py" "$out/NativeSymbols.mp4" "$out/PortableSymbols.mp4" "$out/results/symbols"
cmake -S . -B build/simulator -DREMANGA_SWIPE_COMPARISON=OFF
scripts/build.sh simulator
```

XCTest drives six drags with a hold before release. Rows 0, 2, 3 and 4
exercise one trailing action at four heights. Row 1 exercises two leading
actions with full swipe disabled. Row 5 exercises a full swipe whose
handler reports failure, allowing observation of expansion and return.

`frames.py` decodes every presentation frame and can export raw movement
samples when run directly with one or more movie paths. `compare.py`
pairs each native sample with the nearest portable sample within 35 ms
in the first 550 ms of release motion. The initial visible displacement
past the held position defines time zero. For full expansion the script
interpolates the time when the red bounding box crosses 270 points, after
the marker has moved offscreen. It uses the closest recorded frame, which
may fall just before zero. The CSV leaves unobservable travel empty.
The contact sheet shows selected frames
at the requested relative times. Repeated samples and gaps are possible
because simulator recordings use variable presentation intervals. The
ordinary color span is measured across the horizontal center line and
includes gaps. The leading case separately measures the blue button’s
visible width and height. The script also compares its right edge to the
marker displacement throughout the gesture, including closure. Downsampling
and video chroma bleed can shift an edge by a point or two.

For the expansion and secondary reveal metrics, take the mean absolute
paired difference in ColorSpan (full) and SecondWidth or SecondHeight
(leading) for UIKitMs from 0 through 300. This excludes the handler’s
subsequent cancellation. `symbols.py` selects pairs near 400 ms and
measures the visible white glyph inside each red button in the original
3× video, excluding the label. It saves the crops in `glyphs.png`.

## Collection data source updates

The same project generator can build the independent UIKit app in
`UpdateReference.m`. UIKit uses item and section operations on a mutable
data source. `UpdateSample.hpp` makes the corresponding changes with
diffable snapshots in NXKit. Both apps use a light plain list, a fixed
initial offset, 64, 96 and 144 point rows, and distinct marker columns
for each identifier. The first ten changes run automatically. XCTest
then taps an exposed destructive action and does a full swipe.

Use the simulator profile and build flag above. The comparison needs
NumPy, FFmpeg and ffprobe. Use a separate output directory from the
original swipe comparison.

```sh
sample=ThirdParty/NXKit/Demo/SwipeComparison
out=build/updates
python3 "$sample/capture.py" "$device" UpdatesNative "$out"
python3 "$sample/capture.py" "$device" UpdatesPortable "$out"
python3 "$sample/updates.py" "$out/UpdatesNative.mp4" "$out/UpdatesPortable.mp4" "$out/results"
python3 "$sample/capture.py" "$device" History "$out"
```

A blue square moves at each commit. Its first recorded frame starts the
clock for that change. The script exports raw marker positions, contrast
and button extents next to each movie. It pairs each UIKit frame through
450 ms with the nearest NXKit frame within 12 ms. It reports mean absolute
differences through 300 ms and fails a comparison with fewer than ten
observable pairs. Frame numbers are zero based. Simulators can drop or
repeat frames. Recheck a recording with gaps before interpreting timing.

The paired CSV tracks one unaffected moving marker per operation where
possible. For reloads it tracks the incoming marker, and for section
deletion the outgoing one, using contrast from 0 (white) to 255 (black).
For reconfiguration it tracks the center of the resized row. The swipe
columns give red button dimensions in points. In `swipes.png` the columns
are UIKit tap, NXKit tap, UIKit full swipe and NXKit full swipe. The
target times are 0, 33, 67, 100, 133 and 167 ms. The separate History
test verifies that only the third fixture entry remains.

Generate just the UIKit Xcode project with
`python3 "$sample/capture.py" - UpdatesNative "$out/reference" --project-only`.
Open `$out/reference/Interaction.xcodeproj` and run the Interaction scheme.
This separate directory keeps the reference project available when a
subsequent capture changes the generated test target.

To export a self-contained scrubber for the paired frames, run
`python3 "$sample/update_viewer.py" "$out/UpdatesNative.mp4" "$out/UpdatesPortable.mp4" "$out/results"`
after running updates.py. This step uses Pillow with WebP support. Open
`$out/results/index.html` in a browser. All measurements come from the
original movies before the viewer crops or compresses them.
