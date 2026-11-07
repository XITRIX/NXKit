# Button parity regression results

Verified on 2026-11-07 using the macOS headless raster harness. Every target
below built successfully and exited with status zero against the final shared
interaction, tracking, color and menu implementations.

| Target | Verified result |
| --- | --- |
| ButtonTests | 1,489 cases passed |
| InteractionTests | 53 native motion-trace comparisons passed |
| ControlScrollArbitrationTests | 34 cases, zero failures |
| GestureTests | Gesture recognizer regressions passed |
| DemoListScrollTests | 40 cases, zero failures |
| HoverTests | Hover gesture regressions passed |
| SliderTests | 35 native geometry cases, 608 endpoint cases and six independent native touch traces passed; moving-release maximum width error 0.285748 points at 60/120 Hz |
| SwitchTests | 38 short-tap/shared-lift cases, 96 attached-trait color cases, zero regression failures |

The button suite includes 1,152 literal native state/color oracle rows, all
twelve styles with real routed contacts and arbitrary UIView labels, shared
glass admission/cancellation/lifecycle, exact 70-point tracking boundaries,
terminal containment, and persistent/reentrant menu behavior. See the
[matrix and reproduction instructions](test-matrix.md).

The oracle is captured UIKit data, generated without a resolver model.
Its input is [`static384-v2.json`](static384-v2.json), SHA-256
`149fb5a93846d5f44bc89adedc0d647a01acda5a169c6575fb086931e2a38480`.

Relevant source snapshot hashes:

| Source | SHA-256 |
| --- | --- |
| UIKit/tests/UIButtonTests.cpp | `ff90885b5293c08ef6c30c5ba5aff42701beb9d7fcf8e0733224eeacbabd217e` |
| UIKit/lib/UIButton.cpp | `87ac8c6c9678cc1a05a02c1334e1d6f2513c5e0ec208c50af6cb47f29e887ece` |
| UIKitCore/lib/UIControl.cpp | `8a6dc96863234962bc2ad2effcf4851ddd24e5539e9fd9b958ba7a267bfc1075` |
| UIKit/lib/BackdropEffectView.cpp | `52fdd8c9b49f94a63ab3e9cb0be064ad7729b3d0e538d342112a50265cbb9c46` |

These are focused behavior regressions and existing calibrated control-motion
checks. They do not establish physical-device thermals, sustained refresh rate,
or pixel-identical glass rendering on arbitrary backgrounds.
