# Menu content and touch on iOS 27.3

The native Menu Reference and NXKit Demo ran on an iPhone 18 Pro simulator
at 402 × 874 points, 3× scale, on iOS 27.3 build `24C5049d`. Both apps
used the same trailing button, action titles, system symbols, and Light
and Dark presets. The captures use NXKit's normal Metal renderer.

The [comparison harness](../../Demo/MenuComparison/README.md) includes
plain and icon actions, selected and mixed states, hidden and disabled
items, destructive and kept actions, inline sections, submenus, deferred
loading, compact columns, and a 30-row scrollable menu.

## Layout

UIKit's accessibility frames measured 250-point panels and 42-point
standard rows, with 10-point top and bottom padding. Full rows with
symbols use a separate icon column around the 17-point title. A selected
or mixed action reserves a mark column independently of its image. A
compact first row consumes about 52 points with four icon-only items or
77 points with three titled items. Inline sections retain their headings
and separators. Activating a submenu stacks a second panel near its
source row and dims the parent.

The native scroll probe measured a 520-point maximum panel height on
iPhone 17e, iPhone 18 Pro, and iPhone 18 Pro Max. NXKit applies that
maximum within the current window's available safe-area height. The
menu starts scrolling when its content exceeds that viewport.

| Light capture | UIKit visible ink (x, y, width, height in pt) | NXKit visible ink (x, y, width, height in pt) |
|---|---|---|
| Plain Copy title | 154.00, 86.67, 38.33, 15.33 | 154.00, 87.00, 38.33, 15.33 |
| Copy icon | 156.67, 82.67, 17.00, 21.00 | 156.67, 82.67, 16.67, 20.67 |
| Selected title | 205.00, 128.67, 64.67, 12.67 | 204.67, 128.67, 65.00, 12.67 |
| Selected mark | 147.33, 130.33, 10.33, 10.00 | 147.33, 130.33, 10.00, 9.67 |
| Mixed mark | 147.67, 176.33, 9.67, 1.67 | 147.67, 176.33, 9.67, 1.33 |
| Pending Loading label | 190.67, 128.33, 70.67, 15.67 | 190.33, 128.33, 71.00, 15.67 |
| Small Copy icon | 153.67, 77.33, 17.00, 21.00 | 153.67, 77.33, 17.00, 21.00 |

These are thresholded bounds at the recorded display scale. The table
distinguishes glyph ink from accessibility or view geometry.

## Touch

| Interaction | Observed outcome |
|---|---|
| Tap disabled action | No handler runs and the menu stays open. |
| Tap kept action | Its handler runs and the same menu stays open. |
| Drag off the panel | The pressed highlight clears and the menu stays open. |
| Drag from Copy through Selected to Mixed | The highlight follows the contact. Releasing runs Mixed and closes the menu. |
| Hold the source and drag into Mixed | The initiating touch can choose Mixed and closes the menu when released. |
| Pan a long menu | The list scrolls and clears its tentative row highlight. The glass keeps responding at the contact until lift. No action runs. |
| Pull past the top or bottom of a long menu | The rows rubber-band within the pane and return to the edge on release. The menu stays open. |

The portable gesture test verifies the SDL-drawn action readout. The
native test uses accessibility and both tests retain screenshots. The
video analysis follows the original presentation timestamps to inspect
the highlight as it moves through Copy, Selected, and Mixed.

| First sampled highlight event | UIKit relative time | NXKit relative time |
|---|---:|---:|
| Copy reaches the comparison threshold | 0 ms | 0 ms |
| Highlight reaches Selected | 87 ms | 172 ms |
| Highlight reaches Mixed | 237 ms | 328 ms |
| Highlight clears on release | 522 ms | 622 ms |

These are elapsed times from the first Copy frame with blank row
luminance below 245. The source recordings have variable frame durations,
so elapsed time and frame count measure different aspects of the replay.
The same 240-point scroll gesture finished with Item 06 at the top in
both apps. Item 07's upper ink edge settled at y=109 in UIKit and y=116
in NXKit.

## Verification boundaries

The matched captures cover these menus and gestures on one simulator
profile. The height probe adds two phone sizes. Exact animation timing,
Glass refraction, individual glyph rasterization, scroll indicator
appearance, and physical-device behavior remain open. System menus,
key commands, and native accessibility bridging are outside the current
portable presentation API.
