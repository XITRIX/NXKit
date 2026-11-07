# Independent UIButton state audit

This is a read-only audit of the production resolver snapshot in
`state-audit.resolver.cpp` against the retained iOS 27.0/24A434 native oracle.
It does not execute NXKit and does not establish animated or raster parity.
The script records the complete production source hash and the narrower frozen
resolver hash. If production subsequently changes, it warns that its model
describes the frozen snapshot.

Run `python3 docs/button/pressed/state-audit.py` to regenerate the report.

The audit visits all 2,304 authored native matrix rows and 480 custom-color
rows, then compares 32 retained native glass material states. This produces
3,232 meaningful foreground/image/fill/tint comparisons, with a tolerance of
one RGBA8 component. Inactive title/image inspection colors are excluded:
native UIKit leaves their unused properties at unrelated defaults. Every
native matrix row used its recorded, verified actual appearance trait.

## Confirmed baseline mismatches

Eight comparisons fail, belonging to two rules. Neither failure is explained
by color quantization.

1. **Dark gray/bordered buttons with an explicit foreground blend toward
   white too strongly when highlighted.** Native custom fields 0 and 2 return
   red `[1, .1, .1, 1]`; the snapshot's shared plain/gray branch produces
   `[1, .2, .2, 1]`. The four failing rows are gray and bordered, dark mode,
   highlighted, with either foreground-only or foreground plus background
   customization. White default foregrounds conceal this difference.

   Small repro: create `grayButtonConfiguration()`, set
   `baseForegroundColor = UIColor::red`, install on a dark-trait button, then
   call `setHighlighted(true)` and lay out. Repeat with
   `borderedButtonConfiguration()` to cover the adaptive alias.

2. **Selected regular glass must replace an explicit foreground with white.**
   Native regular-glass custom fields 0 and 2 return `[1, 1, 1, 1]` when
   selected, in both light and dark appearance. The snapshot preserves the
   explicitly supplied red because its white override is conditional on an
   unset `baseForegroundColor`. This yields the other four failing rows.

   Small repro: create `glassButtonConfiguration()`, set
   `baseForegroundColor = UIColor::red`, install, then call
   `setSelected(true)` and lay out. The selected accent fill remains correct;
   the foreground is the mismatch.

Native input row identities, expected and modeled RGBA values are retained in
`state-audit.json`. The other 3,224 comparisons pass within the stated
representation tolerance, including all 64 default glass fill/tint channels.

## Current fix verification

The subsequent production resolver fixes both rules: dark gray/bordered
buttons use a .10 white overlay for customized foregrounds, and selected
regular glass forces white independently of the base foreground. A bounded
source-rule check against the eight original native rows now matches **8/8**,
with zero remaining failures among those eight comparisons.

`state-audit.fix-verification.json` records the checked source expressions,
current complete-source and resolver SHA-256 hashes, exact native JSON row
pointers, expected/current RGBA values, and per-case tolerances. This is a
source-level confirmation, not an executed NXKit binary or animation test.
The original frozen resolver, baseline report and eight failing values remain
unchanged; the old frozen model was not rerun and relabeled as a passing
current implementation.

UIImage copy metadata remains a separate follow-up. The retained native
`image-geometry-v2.json.gz` cases `/metricCopies/0` and `/metricCopies/1` show
that symbol reconfiguration resets alignment while preserving custom baseline
14, and raster reconfiguration returns a nonnull raster preserving its size,
alignment and baseline. Those cases require their own implementation and
regression verification. The keeps-presented menu concern below still needs
a focused native continued-presentation trace. Neither is closed by these
eight color checks.

## State and update paths reviewed

- Derived foreground is stored separately from the public base foreground.
  The background's internal resolved-color setter preserves customization
  provenance. This agrees with the retained native normal → disabled → normal
  updated-copy sequence; ordinary user customization still fixes the color.
- Disabled resolution takes precedence over highlighted resolution. Regular
  glass's selected fill is installed before disabled foreground resolution,
  preserving the selected accent fill for selected+disabled as in the eight
  targeted native extra cases.
- Prominent glass uses material tint, with neutral tint when disabled.
  Prominent clear glass's custom background green keeps alpha .75 for
  disabled cases, uses alpha .75 for light highlight, and gains a .05 white
  overlay for dark highlight. The targeted native cases agree with the source.
- Physical activation toggles selection before touchUpInside, then invokes
  primary action while highlighted. Programmatic primary dispatch does not
  toggle; programmatic touchUpInside dispatch adds its primary action. The
  native traces and current dispatch structure agree for the measured masks.
- Override → handler ordering, deferred/coalesced invalidation, nil public
  configuration with a handler, and initial selected menu-action title
  resolution have corresponding working source paths.
- The snapshot intentionally gates fluid deformation on actual tracking or a
  select-key press, rather than an authored highlighted state alone. Its held
  drag path restarts the finite feedback clock after a settled press. Physical
  spring/deformation laws are being measured separately and are not validated
  by this color audit.

## Source-level menu concern requiring a native case

For `UIMenuElementAttributes::keepsMenuPresented`, the current menu handler
calls `dismissMenu()` followed by `presentMenu()`. This temporarily clears
held state, reconstructs the overlay, and sends `menuActionTriggered` again.
That is observably different from retaining the existing presentation. The
retained native menu trace only covers ordinary menu choices, so this audit
does not label the exact extra event ordering as an empirically confirmed
native mismatch.

A focused probe should choose one keeps-presented action twice while counting
`menuActionTriggered`, observing `isHeld`, and preserving scroll position.
The expected product behavior of the flag is continued presentation; the
current reconstruction can reset scroll and focus even before comparing
private native presentation details.

## Coverage limits

The retained oracle does not record subtitle text color, activity or popup
indicator foreground, arbitrary combinations of selected/highlighted/disabled
for classic styles, nondefault selection-update flags, callback-reentrant
configuration mutations, or full nested/keeps-presented menu behavior. Those
properties require new native probes before a claim of complete state parity.
No unobserved subtitle dimming or combined-state rule was inferred here.
