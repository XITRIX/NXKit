# UIKit menu lensing on iOS 27.0

## Shared morph settings on iOS 27.3

For the iPhone 15 Pro Max symbol images on iOS 27.3 build `24C5058a`,
UIKitCore has separate context-menu and zoom adapters for liquid morphing.
AnimationKit contains the shared liquid morph engine and spring behavior
settings. REA followed the AnimationKit morph specification's class entry
into a helper that registers distinct content, horizontal position, vertical
position, width, height, and transform controls. This is static evidence of
the available channels. The helper does not establish which spring constants
UIKit selects at runtime for any given presentation.

| Observation | Evidence |
| --- | --- |
| AnimationKit and UIKitCore Mach-O identity and function metadata | REA `ev_725d260b7a237a47f0c5815293d836fa91560223a65009ca3db3fc8adf6bd481`, `ev_2ceabced4d7e824f905dc2782a6440acb2aab7e0e25a25213f1bba7a0be76cf8` |
| The morph specification entry calls directly into the settings helper | REA `ev_cfd0a09e1388bfe0abf478b193ea83487df1ffa312586231c0040277dc266a08` |
| The helper registers the position, size, transform, and content channels | REA `ev_bf9247e9c6f7e2d0bee1470de5baa78a9177c47ddd6e6cdfc170147da0e66562` |

## Lens sampling on iOS 27.0

The reference was the iPhone 17 Pro simulator on iOS 27.0 build `24A434`. Xcode's cache extractor materialized the shipped UIKitCore and AnimationKit libraries in a temporary directory. UIKitCore imports AnimationKit's MagicMorph types. REA resolved the displacement setter in AnimationKit. A separate Xcode fixture sampled the native four-row menu's presentation layers during opening and closing.

| Finding | Evidence |
| --- | --- |
| AnimationKit sets `filters.displacementMap.inputAmount` and the SDF effect height. Its size scaling caps the short side at 250 points, with a 75-point unscaled displacement limit. | REA `ev_9489cb483ff7d0371b287c3ec5876bbc023c11978c2e068fe2c477777dc501f7` |
| The displacement pass is configured over portal content and a separate SDF lens layer. | REA `ev_fff23f46cd1246cd0bfdfe24adb31630735f20ad2de98e0b937d3591de6db298` |
| The live SDF reports curvature 1, angle 0, mask offset 0, and element gradient ovalization 0.5. Opening uses a 56.4-point target limit for a 250 × 188-point menu. Closing toward the 44-point navigation source uses 13.2 points. | Xcode fixture model and presentation reads |
| The moving menu surface starts near its source, reaches roughly 38 points of downward excursion, and grows temporarily from 250 to about 256.6 points wide. The opening lens height starts at 20 points before the displacement ramps up. | Xcode fixture presentation-layer time series |

These are representative presentation samples. The timestamps begin at the first fixture sample of each transition and can vary by one display frame.

| Opening elapsed | Displacement input | SDF height | Shared blur radius |
| ---: | ---: | ---: | ---: |
| 24 ms | −7.44 pt | 24.80 pt | 1.05 pt |
| 58 ms | −21.70 pt | 34.01 pt | 2.37 pt |
| 108 ms | −34.75 pt | 40.63 pt | 2.88 pt |
| 158 ms | −28.65 pt | 31.41 pt | 1.71 pt |
| 210 ms | −19.34 pt | 20.63 pt | 0.69 pt |
| 294 ms | −8.33 pt | 8.69 pt | 0 pt |

NXKit uses the sampled displacement, height, and blur curves with the recovered size scaling. It blurs the menu foreground with a Gaussian and evaluates one coordinate per output point using the existing portable QuartzCore lens equation. The coordinate fold replaces the earlier layered reflection, which left detached copies of letters and symbols. The recorded geometry also informs the opening descent and the rounded shoulder as the panel reaches full width. [Portable lens equation](../liquid-glass-lens/native-settings/air-findings.md)

Hopper timed out starting full analysis of UIKitCore. The UIKit runtime trace supplies the shape and timing measurements. The private UIKit spring settings, exact portal-coordinate transform, and navigation-source foreground remain unresolved. The port retains the time-fitted motion for the rest of the transition.

## Shared navigation platter comparison

The four-row menu was recorded opening and closing on the same iOS 27.0
simulator. At the selected opening frame both bright outlines measure
238 × 183 points and start at x = 145. The native frame is at 39.536667 s
in its recording and starts at y = 86. The NXKit frame is at 16.555 s and
starts at y = 89. At this size the warped foreground is continuous in the
NXKit frame. UIKit pulls the outer glyphs farther toward the rim.

The NXKit recording starts to open at 16.390 s and starts closing at
17.841667 s. The shared-platter UI test and the macOS glass-container,
button, and navigation tests passed.
