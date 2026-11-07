# Button press regression matrix

`UIKit/tests/UIButtonTests.cpp` supplements the authored-state gallery with real
`UIWindow` touch and keyboard/controller routing. Authored `highlighted=true`
alone is deliberately separate from a physical contact.

The pressed regression additions cover:

- 72 combinations: twelve configuration factories × normal/selected/disabled ×
  configured labels/arbitrary UIView labels. Each enabled combination samples
  contact, a sustained hold, movement inside, movement outside, reentry, release
  and cancellation. It preserves an application-authored nonidentity button
  transform, the styled surface transform and the content transform. A press
  must not install a separate shrink/scale animation.
- Eight combinations of shared glass with keyboard/controller input: four glass
  factories × configured/custom labels, checking hold, release and cancellation.
- Sixteen glass/label combinations of scroll arbitration: an early pan must
  never start material feedback; a stationary touch admitted by the scroll view
  must start feedback, and later scroll takeover must cancel and settle it.
- 32 glass/label/lifecycle combinations: disable, hide, removal and reparenting
  must retire the active contact; restoring availability permits a new contact
  and exactly one subsequent activation.
- Eight custom-color regressions from the independent native state audit:
  dark gray/bordered highlighted foregrounds use a ten-percent white overlay,
  and selected regular glass replaces an explicit foreground with white.
- 24 routed tracking-allowance cases: twelve factories × configured/custom
  labels. Initial hit testing remains strict, while an admitted contact can
  move 69 points outside the bounds and still activate. Movement 71 points
  outside sends drag-exit; reentry sends drag-enter. An outside-up retires the
  glass interaction even when its highlight has already disappeared.
- Three persistent-menu callback cases: kept actions preserve overlay/list/row
  identities and scroll offset, refresh checkmarks in place, and send no extra
  opening event. Dismissal or replacement from the callback takes precedence.
  The owner stays held/highlighted without tracking or synthetic glass inflation.
- Two setter-order cases verify that a primary selection menu initially
  displays its first action's title/image when no action is already selected.
  Installed menu/action metadata is copied, source actions remain unchanged,
  and current content is inspectable before the configuration's layout flush.
- 1,152 literal native combined-state/color oracle rows: twelve factories × two
  appearances × eight highlighted/selected/disabled masks × default/flipped
  automatic-selection policy × default/red-foreground/red-foreground-and-background.
  These compare actual configured title, subtitle, image and resolved-fill
  colors, including disabled+highlighted combinations. The baseline rows also
  compare native installed/updated policy values and updated public colors.
  The data generator reads captured values and contains no appearance resolver.

The material assertions inspect the shared backdrop renderer's interaction
state, not a button-specific spring. Deterministic animation stepping uses the
same `BackdropEffectView::_advanceInteraction` implementation as its display
link. This does not assert that authored view transforms are the glass shader's
optical transform: the shared interactive glass effect retains its own normal
deformation while button, fill and content geometry remain unscaled.

The full suite contains 1,489 cases including the preceding 172 configuration,
geometry, dispatch, ownership, menu, pointer and rendering regressions. Final
execution results are recorded alongside the implementation verification.

Reproduce using the existing raster test target:

```sh
python3 docs/button/pressed/test-oracle.py
cmake --build /path/to/raster --target ButtonTests
/path/to/raster/ButtonTests
```

The generator reads `static384-v2.json`, validates complete coverage and the
actual appearance, and embeds its SHA-256 in `test-state-oracle.inc`.

These tests use a simulated event stream and deterministic animation time. They
do not establish physical-device thermal behavior or a sustained display rate.
