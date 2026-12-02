# Search, segmented, and activity controls

The controls use shared UIKit component code and the NXKit renderer. Native
fixtures run only during development. The public API comparison uses the iOS
27.1 SDK declarations and observations on an iPhone 18 Pro simulator running
iOS 27.3 at 3×.

## UISearchBar

Native standalone fitting was 64 points, including a 44-point capsule.
The search text used a 17-point medium system font and began about 39.7 points
from the field's leading edge. The native clear glyph measured 20 points and
its visible trailing inset measured about 14.3 points. The inline navigation
search uses its own 54-point reservation.

The portable bar uses these layout measurements with NXKit glyphs and
materials. The clear glyph has a separate, larger hit region. The Cancel X
sits inside the button's glass content and remains centered as the material
moves during a press or drag. It uses the public `xmark` at body point size,
medium weight and large scale when a symbol provider supplies it. The
navigation row uses wider insets on wide portrait viewports. Native
observations at 390, 402 and 440 points are retained in REA as
`ev_1105bf5204c54a73e2d0ed80dde45074de57bfcd83d1a7668b9366a33bf6b965`.
Public bar and field appearance overrides,
prompt, scope titles and selection, accessory
buttons, editing delegate vetoes, and SDL-supported keyboard traits live
in the component. The search field uses NXKit's portable `UITextField`.
Native search tokens, the input assistant, the OS Return-key label and
Look to Dictate depend on text-input or OS APIs beyond this implementation.

[Apple UISearchBar API](https://developer.apple.com/documentation/uikit/uisearchbar)

## UISegmentedControl

Native empty height was 32 points for fitting and 31 points intrinsically.
The fixture observed no initial selection, equal widths by default, a 64-point
explicit width under proportional layout, and replacement of a segment's
visible image by a title while retaining its action. The native fixture also
checked selection and momentary state and verified that preferred action
images take precedence.

The moving selection uses the shared `LensView`. Its resting selection has a
fill without an optical rim. Its default fill is the dynamic
`UIColor::_controlForegroundColor` used by the native lens on iOS 27.3.
It is opaque white in light style and `#EBEBF5` at 30% opacity in dark
style, rising to 38% with Increase Contrast. Setting a selected segment
tint overrides the default. An active drag uses the location of each touch
sample, preserving the grip offset when the touch started on the lens and
interpolating widths for unequal segments. Once contact begins inside the
row, drag tracking projects motion onto the horizontal axis and clamps at
the end segment centers. The raised frame adds 24 points of width and
16 points of height around the center. The idle control retains its
original layout. Like the TabBar, two stationary foreground rows carry
regular and selected styles. The regular row is masked by the live lens
silhouette. The selected row is sampled by the lens, so titles and images
refract as its edge crosses them. A horizontal pan or a 180 ms stationary
hold starts tracking and lifts the lens. Quick vertical pans still scroll.
The lift starts from the visible pose. The TabBar selection spring moves the
lens toward the finger and follows changes in the target until it catches up.
Releasing during the approach continues toward the committed segment before
landing. Tapping a different segment uses the same lift, travel and landing.
Custom selected backgrounds retain their state-specific appearance. Titles,
images, actions, enabled state, width, content offset, and style overrides including title shadows
are available per segment where UIKit defines them. Portable unavailable
indices have defined C++ behavior. OS drag spring loading and accessibility
bridges depend on framework infrastructure.

[Apple UISegmentedControl API](https://developer.apple.com/documentation/uikit/uisegmentedcontrol)

## UIActivityIndicatorView

The native fixture observed a zero frame on default construction, a 20- or
37-point intrinsic size by style, hidden and stopped defaults, custom frame
preservation across style changes, and style-specific color reset. Repeated
start and stop calls preserve UIKit's visibility semantics.

The iOS 27.3 visual reference shows separated radial strokes that brighten
in sequence. The medium reference occupies 20 points and the large reference
draws about 35 points inside its 37-point fitting frame. NXKit draws eight wider
constant-width blades with symmetric end caps and a continuously interpolated opacity trail. A single layer draws the indicator and requests frames while
visible and attached. Tests cover explicit frames, all five enum values,
color reset, visible stopped state, raster bounds at 1×, 2× and 3×, and
transparent gaps between spokes.

The 3× comparison aligned the ink bounds by integer translation without
resizing. In light appearance, the medium blade mask intersection over
union improved from 0.35 to 0.84 and the large from 0.38 to 0.96. In dark
appearance those values improved from 0.36 to 0.85 and 0.40 to 0.96. The
large drawing now has the native reference's 106 × 106 pixel ink bounds
at the sampled threshold. The raw color difference includes the independent
animation phases of the two captures. At two samples on the body of the
vertical blade, UIKit and NXKit each measured 8 and 8 pixels for medium
and 16 and 16 pixels for large.

[Apple UIActivityIndicatorView API](https://developer.apple.com/documentation/uikit/uiactivityindicatorview)

## Development evidence

The native probes use the public controls to measure geometry and state.
REA retained the segmented fixture console as
`ev_52b3d818de310b53921a882fbcabd3010b8a384b197ac6a660503e8844eff277`
and a successful read of the activity fixture's measurement artifact as
`ev_18300d728fb92d8b5a3a79e9929afba9fbea342c7118b874d2e6ee8339a33b4c`.
The search fixture returned its completed measurements in the partial console
observation. A successful read of the saved observations is
`ev_234fcb9822a58a8b1e758885a886d1167f91c2e5c43ede5f663ee527df6ee00d`. Hopper timed out opening the analysis bridge for iOS 26.5
UIKitCore. The component findings come from the SDK and the running
iOS 27.3 fixtures.

The host regression targets are `UIKitActivityIndicatorTests`,
`UIKitSegmentedControlTests`, `UIKitCollectionListSearchTests` and
`UIKitNavigationTests`. The UIKit kit retains its native-tool-independent
C++ APIs and renderer on supported platforms. Generic Objective-C archive,
appearance-proxy and accessibility APIs are separate framework features.

The iOS 27.3 Metal gallery showed the empty and populated search states,
selected segments and running and stopped indicators in light and dark
appearance. A scripted pair of SDL touch sequences cleared text and
committed a new selection on release. The running indicator changed
framebuffer pixels over time and the visible stopped indicator stayed
static. ReManga Catalog search opened the Simulator keyboard with its
navigation transition intact.

## Aligned state verification

The visual follow-up used matched content, control frames and appearances on
the iOS 27.3 iPhone 18 Pro simulator at 3×. Search comparisons include empty,
populated, cancel, disabled, bookmark, selected results, prominent, focused,
and two scope selections. Segmented comparisons include selected, unselected,
proportional, disabled and momentary states, plus an XCTest hold, drag and
release. Activity comparisons include all five styles in running, custom-color
running, visibly stopped and hidden states.

The comparison records per-state pixel counts for any RGB channel change
and mean absolute channel error divided by 255. Search and activity samples
use the union of foreground pixels, while segmented samples use the matched
control rectangle. Interaction samples also include the area around the lens.
A hidden spinner with empty foreground has no foreground error to average.
The visible comparisons exceed the requested 0.1% threshold. Spinner samples
were captured at independent animation phases. The outlined NXKit lens,
glass, original glyphs, and spinner contours account for further differences.

The aggregate state report was captured by REA as
`ev_1344e9745f30b5da1f637b170743b33cc0d2e19d930192382462bff8cf39bb4c`.
The ten hidden spinner pairs had zero RGB differences when the native and
NXKit frames used the same simulator screenshot path and background.

The Cancel and segmented follow-up repeated the 20 SearchBar and 16 resting
segment comparisons. The segment replay added a stop inside the starting
segment. A 25-point drag moved the rendered lens 75 pixels at 3× in both
UIKit and NXKit, in light and dark. Removing the idle rim reduced resting
selected error from 3.676% to 2.200% in light and 3.043% to 2.366% in dark.
Across the captured states, normalized mean RGB error ranges from 0.545%
to 8.063% for SearchBar and 0.628% to 2.366% for segmented. REA retained
the updated comparison counts as
`ev_9c962ff4201f2cd859bd5a3a9d23ddaf9e66b3f1a28bc73c4f08bbeb0c91ff3d`.

The follow-up iOS 27.3 pointer replay measured a 121 × 44-point raised
middle lens from a 97 × 28-point rest frame. The native fixture remained
raised through holds outside every side and through re-entry. It committed
one selection on release in each replay. REA captured the trace summary
as `ev_c75cea90c2b9efa750ecd9870832d93f6e9953846860cfc48e252fe0d639a0fe`.
