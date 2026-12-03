# Glass menu motion on iOS 27

See [menu content and touch](content-and-input.md) for the iOS 27.3
comparison of rendered rows, scrolling, deferred actions, and gestures.

The current UIKit and NXKit comparison uses one iPhone 17 Pro simulator profile at 402 × 874 points, iOS 27.0 build `24A434`, and Light appearance. The two samples use the same commands and the native iOS 27 light backdrop resolved as sRGB `#F2F2F7`. Simulated test input used the same menu order in both apps. The comparison covers menus with two, four, and six actions from a shared platter and separate capsules, plus the standalone Glass menu and controller zoom in each layout.

## Shared navigation Glass

The menu material stays in the navigation bar’s `GlassContainerView::contentView()` from opening through dismissal. The bar supplies the container geometry for shared and separate capsules. The window overlay draws the isolated source and menu pair above navigation accessories, then draws the menu foreground and handles input. As the source shape moves into range, the pair uses the same signed-distance union and backdrop sample. Unrelated capsules keep their own outlines. [Apple’s UIGlassContainerEffect documentation](https://developer.apple.com/documentation/uikit/uiglasscontainereffect)

On the iPhone 18 Pro simulator with iOS 27.3, the navigation pane stayed
close to its resting size during an in-pane drag. The controlled eight-row
fixture had a resting 250 × 356-point pane. With a 652-point pull starting
in the top row, native UIKit moved the top and bottom edges down about 23
and 45 points. The leading edge moved in 16 points and the trailing edge
held its alignment.

NXKit uses a low-gain pull inside the pane and a stronger response based on
how far the contact crosses its resting edge. The panel and foreground
stretch together. The row capsule changes targets from its current
presentation position using a short ease-out. Contact light continues to
follow the finger. During the opening morph, foreground refraction uses a
device-pixel raster grid and computes the lens geometry in points.

An outside tap dismisses the menu and is consumed. For a contact that
starts outside the visible menu stack, the pan recognizers under the
contact also receive touch-down. When an underlying pan starts, the menu
closes while the same contact continues the pan.

The menu starts at the presenting view's center. Both materials move on one clock. The presenter shrinks while the menu widens and descends, then the menu settles with a damped spring. Dismissal starts with a measured downward excursion. The pane narrows into an elongated shoulder while the presenter grows back within its resting outline. The final circular endpoint is transparent. Dismissal reads the source's live position, including movement from an outside pan.

`UIGlassMorphTransition` shares this motion between a glass button and a glass-backed view or controller. The pair composites through the same glass container and source artwork draws after the backdrop sample. A presentation that fills its viewport uses a broader early pane and temporarily dims the background, following the recorded system zoom.

Standalone glass buttons use the same material union as navigation presenters during the handoff. Their titles, symbols, and custom foreground draw after the menu backdrop samples the scene, clipped to the moving button glass. The menu rows still receive their own refraction.

## Native shared middle button

The [native frame trace](native-shared-middle-frames.md) retains the recording’s presentation timestamps. The thresholded bounding box approximates the bright face and excludes most of the shadow. The optional scanline metrics measure the span of that same connected silhouette at two screen ordinates near the platter’s lower edge.

| Event | Recording time | Bright bounds (x, y, width, height) | Visible change |
| --- | ---: | --- | --- |
| Source platter | 67.962 s | 225, 62, 162, 44 | The pressed symbol dims before the surface moves |
| Platter contracts | 68.010 s | 258, 68, 94, 48 | The surface pulls in toward the pressed segment |
| Round bubble | 68.027 s | 262, 74, 73, 73 | Height initially grows faster than width |
| Lowest top edge | 68.112 s | 170, 103, 201, 167 | The top has descended 41 points and the ink is still soft |
| Widest observed frame | 68.263 s | 134, 64, 255, 191 | The bubble briefly exceeds the resting width |
| Open endpoint | 68.548 s | 138, 62, 249, 188 | The panel steadies at the bar’s trailing edge |
| Closing descent | 70.118 s | 182, 111, 184, 150 | The rows have dissolved and the surface is rounding |
| Compact bubble | 70.235 s | 261, 68, 80, 87 | A small bulb is returning to the pressed segment |
| Reconnection | 70.267 s | 249, 64, 109, 66 | The bright contour widens through the neck |
| Platter settling | 70.396 s | 230, 70, 151, 31 | The three symbols have returned |

The threshold does not include the full faint outline of the resting platter. The simulator captures show the geometry and timing at this scale. Native per-glyph refraction and finer optical bending remain approximate in NXKit. The working controller zoom remains timed, with gesture-driven zoom and native accessibility bridging outside this comparison.

## NXKit comparison

During the early descent, the native bubble measured 127 × 123 points with its top at y=90. The previous NXKit build on this same simulator reached y=95 at 162 × 126 points. The tuned capture measured 121 × 118 points at y=89. The deepest top edge reached y=103 in both current recordings, about 109 ms after the first native contraction and 107 ms after the first NXKit contraction.

The separate middle-menu capture confirmed that choosing the menu’s actual source for the blend lets the panel descend while the neighboring capsules remain independent. [Original NXKit frame trace](nxkit-shared-middle-frames.md)

### Closing and settled content follow-up

A fresh pair of shared-platter recordings used the same iOS 27.0 simulator and measured the wider portion of the lower neck. The table compares frames with similar outer bright widths. The time is relative to each recording's first visible closing movement.

| Recording | Close time | Bright bounds (x, y, width, height) | Span at y=106 | Span at y=118 |
| --- | ---: | --- | ---: | ---: |
| Previous NXKit | 232 ms | 256, 69, 107, 54 | 48 pt | 33 pt |
| Updated NXKit | 198 ms | 254, 66, 111, 65 | 41 pt | 39 pt |
| Native UIKit | 198 ms | 248, 64, 112, 66 | 43 pt | 42 pt |

Nine milliseconds earlier, the updated NXKit outline was 104 points across and spanned 42 points on both scanlines. The smoothed curves preserve the measured overshoot and eliminate the velocity steps between samples. The shared platter and returning bulb accelerate together during closing. The bulb stays extended into the reconnection while its shoulders narrow, and the carrier begins spreading sooner. The recorded native shoulder extends farther left and the final handoff settles sooner. Native blur and refraction on individual navigation symbols are still approximate.

Full-size rows use 17-point text and an independent 22-point symbol column. In the settled middle menu, the four title starts are within half a point of the native capture at the same screen coordinates. The Copy symbol's visible height goes from about 27 to 21 points, compared with about 20 points in UIKit. The panel radius is 32 points, constrained by the available panel size. The native and updated bright contours agree to within about one point along the sampled upper-left corner.

### Shared-platter closing silhouette and fade

The shared navigation platter uses a shorter, wider bulb during the return and maintains overlap while the platter spreads. The width and height adjustments scale with the difference between the menu and the pressed segment.

The grouped Glass shader uses the visible opacity of each surface during material handoff. An opaque platter remains visible through the fading bubble, while the exposed portion of the bubble follows its own opacity. The same coverage calculation applies to both the direct and batched renderer paths.

The iPhone 17 Pro simulator recordings on iOS 27.0 build `24A434` show the returning bulb at comparable heights before the platter spreads. These measurements use the bright outline and include any visible part of the shared neck.

| Recording | Timestamp | Bright width × height |
| --- | ---: | ---: |
| Native UIKit | 41.626667 s | 83 × 98 pt |
| Previous NXKit | 18.000 s | 75 × 98 pt |
| Updated NXKit | 25.786667 s | 89 × 99 pt |

The updated frame starts at y = 74, two points below the native frame. The final fade at 25.953333 s keeps the body of the platter evenly shaded. The shared-platter UI test and the macOS glass-container, button, and navigation tests passed. The raster fixture checks that the overlap retains its opacity while the part of the bubble outside the platter fades.

### Closing pace and navigation foreground

The shared menu holds its width and height longer while returning to the pressed segment. The later acceleration still brings the glass back onto the carrier's existing handoff clock.

Native iOS 27 presentation-layer samples show a changing crop for the bar foreground and a Gaussian filter on its portal. NXKit clips the bar's foreground to the moving glass outline and applies a Gaussian blur in screen points. The resulting symbols keep their resting dimensions and spacing as the crop narrows. The blur fades out as the glass settles. The focused raster test covers a full-width central glyph, an outer glyph removed by the crop, blur, and the restored rest state.

The closing recordings on the iPhone 17 Pro simulator use iOS 27.0 build `24A434`. They align when the top of the menu first crosses y = 73 points, found by interpolation between recorded frames. A second interpolation gives the time the bright silhouette reaches each height.

| Returning height | Native UIKit | Previous NXKit | Updated NXKit |
| --- | ---: | ---: | ---: |
| 111 pt | 133 ms | 120 ms | 137 ms |
| 98 pt | 152 ms | 132 ms | 147 ms |
| 86 pt | 170 ms | 147 ms | 161 ms |

The updated recording still crops the neighboring slider symbol sooner than UIKit. The shared-platter and separate-button simulator tests passed, along with the macOS glass-container, button, and navigation tests.

### Navigation glass rim during reconnection

The carrier originally used one opacity curve for the whole layer. The grouped shader applied that opacity to the carrier's portion of the merged rim, so the top edge was faint even after the carrier and menu outlines connected.

The shared carrier now keeps its glass present through the short opening handoff and restores its rim earlier on closing. The cropped and blurred bar symbols retain their separate reveal timing above that surface. The two surfaces still share their signed-distance union and backdrop sample.

The aligned iPhone 17 Pro simulator comparison on iOS 27.0 build `24A434` shows the carrier's top contour during the return. The updated NXKit frame at 33.796667 s has a continuous rim around the top of the carrier while its middle symbol is still faint. Its top corners are squarer than in the native sample. The simulator shared-platter test and macOS glass-container, button, and navigation tests passed. The raster fixture compares identical glass pixels while the foreground opacity changes.

### Navigation glass cap during reconnection

The earlier carrier animation compressed the whole platter horizontally. That also compressed the horizontal radius of the corners, so the top cap looked flat and its sides turned down abruptly. The carrier now renders its glass using a narrower material frame and the usual corner radius at that size. The container union and foreground clip use the same material frame. The bar's layout and glyph positions remain independent of it.

The raster test compares the animated cap with a capsule created at the same narrow width, both on its own and joined with a second glass surface. The tests passed on macOS, and the shared-platter comparison on the iPhone 17 Pro simulator with iOS 27.0 build `24A434` shows the rounder top at 37.370 s.

### Foreground self-reflection

A native iOS 27.0 probe presented the six-action menu with alternating red and blue symbols. During both directions of the morph, the probe recorded a Gaussian blur followed by a displacement filter and a rounded signed-distance lens layer over the foreground portals. The transient filter was absent once the menu settled. The native Glass backdrop remained a separate layer.

The menu's row foreground uses this optical pass. The navigation item's
labels and symbols are composited after the paired glass samples its
backdrop. Their fade, blur, and clipping still follow the source carrier
during the transition.

The [REA and Xcode follow-up](rea-optics.md) recovered the native size scaling and measured the separate displacement, SDF height, and blur channels. NXKit remaps one Gaussian-blurred foreground sample using the animated panel's rounded geometry. The sample bends at the shoulder and folds toward the rim. The effect tapers as the menu settles, and an interrupted opening carries its current strength into dismissal. The opening descent also follows the measured presentation geometry.

The focused raster test places a colored symbol just beyond the shoulder and verifies that the displacement moves its ink to the rim at 1×, 2× and 3×, and checks that it leaves the original sample position clear. It also checks the unchanged center, the panel clip, and restoration when the transition effect is disabled.

### Opening ease-in and Glass join

The opening clock eases in for 24 ms and rejoins the measured curve by 220 ms. Foreground diffusion follows a separate curve and tails off after the titles become readable. A dismissal that interrupts opening starts from the blur already on screen.

The menu and its source add eight points to the container's blend spacing while they share the material pass. The navigation bar uses 20 points for this pair and its regular 12-point spacing for other members. The raster test covers the wider bridge, an independent neighboring capsule, and restoration after the menu is removed from the pair.

The shared middle-menu recording from the ease-in pass starts opening at 32.366667 s and starts closing at 33.881667 s. The open-content comparison uses frames with a bright outline about 238 points wide. At that size the updated rows retain visible diffusion. In that recording, the opening blur reached zero at 238 ms on the animation clock, compared with about 169 ms when it followed opacity. The later optical trace supplies the current curve.

## Reproduce the measurement

Run the [reference sample](../../Demo/MenuComparison/README.md) with screen recording active. Use the same iOS 27 or later runtime, device profile, and appearance for both apps. Choose the absolute recording times that bracket the transition. The analyzer keeps the recorded frame cadence.

```sh
python3 Demo/MenuComparison/analyze-frames.py native-shared.mp4 middle.csv \
  --start 67.85 --end 70.73 --crop 0 56 402 295 --threshold 245 \
  --section-y 106 --section-y 118
```

In the follow-up, the native middle menu first contracts at 39.376667 s and begins closing at 41.483333 s. The updated NXKit middle menu first contracts at 33.653333 s and begins visibly closing at 35.106667 s. The side-by-side aligns the opening and closing separately. The frame measurements retain each recording's original presentation timestamps.
