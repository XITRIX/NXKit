#!/usr/bin/env python3
"""Compare a source-level UIButton color-policy model to retained native data.

This does not run NXKit or prove raster/animation parity. The report records
the source hash and the branch assumptions used to identify focused repros.
Invisible absent title/image properties are excluded from visual comparisons.
"""
import argparse
import collections
import gzip
import hashlib
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
NATIVE = ROOT / "docs/button/native"
ALIASES = {"borderless": "plain", "bordered": "gray", "borderedTinted": "tinted", "borderedProminent": "filled"}
GLASS = {"glass", "prominentGlass", "clearGlass", "prominentClearGlass"}
TOLERANCE = 1 / 255 + 1e-5


def load(name):
    path = NATIVE / name
    with gzip.open(path, "rt") if name.endswith(".gz") else path.open() as stream:
        return json.load(stream)


def rgba(r, g, b, a=255):
    return [r / 255, g / 255, b / 255, a / 255]


def alpha(color, factor):
    return color[:3] + [math.floor(color[3] * factor * 255 + 1e-7) / 255]


def white_overlay(color, amount):
    result_alpha = amount + color[3] * (1 - amount)
    if not result_alpha:
        return [0, 0, 0, 0]
    # std::lround rounds positive values half away from zero.
    rounded = lambda value: math.floor(value * 255 + .5) / 255
    return [rounded((amount + component * color[3] * (1 - amount)) / result_alpha) for component in color[:3]] + [rounded(result_alpha)]


def policy(style, mode, state, field=None):
    """Transcription of the audited production branch order, not an oracle."""
    kind = ALIASES.get(style, style)
    dark = mode == 2
    enabled = state != 3
    highlighted = state == 1
    selected = state == 2
    tint = rgba(0, 145 if dark else 136, 255)
    label = [1, 1, 1, 1] if dark else [0, 0, 0, 1]
    tertiary_label = rgba(235, 235, 245, 76) if dark else rgba(60, 60, 67, 76)
    secondary_fill = rgba(120, 120, 128, 82 if dark else 41)
    tertiary_fill = rgba(118, 118, 128, 61 if dark else 31)
    base_foreground = [1, 0, 0, 1] if field in (0, 2) else None
    base_background = [0, 1, 0, 1] if field in (1, 2) else None
    background = base_background or tint
    foreground = base_foreground or (label if kind == "gray" or kind in GLASS else [1, 1, 1, 1] if kind == "filled" else tint)
    if (kind == "prominentGlass" or kind == "glass" and selected) and base_foreground is None:
        foreground = [1, 1, 1, 1]
    auto_selection = kind in {"plain", "gray", "tinted"}
    fill = [0, 0, 0, 0]
    if kind == "gray":
        fill = base_background or secondary_fill
    if kind == "tinted":
        fill = alpha(background, .25 if dark else .18)
    if kind == "filled" or kind == "glass" and selected:
        fill = background
    if selected and auto_selection and kind in {"plain", "gray"}:
        fill = alpha(background, .25 if dark else .18)
        foreground = base_foreground or tint
    if selected and auto_selection and kind == "tinted":
        fill = background
        foreground = base_foreground or [1, 1, 1, 1]
    if not enabled:
        foreground = tertiary_label
        if kind == "gray" and base_background is not None:
            fill = alpha(background, .75)
        elif kind in {"gray", "tinted", "filled"}:
            fill = tertiary_fill
    elif highlighted:
        if dark:
            if kind in {"plain", "gray"}:
                foreground = white_overlay(foreground, .2)
            elif kind == "tinted" or kind in GLASS and kind != "prominentGlass":
                foreground = white_overlay(foreground, .1)
            elif kind != "prominentGlass":
                foreground = alpha(foreground, .75)
            if kind == "gray":
                fill = alpha(fill, .75) if base_background is not None else white_overlay(fill, .05)
            elif kind == "tinted":
                fill = alpha(fill, .7)
            elif kind == "filled":
                fill = white_overlay(fill, .2)
        else:
            if kind != "prominentGlass":
                foreground = alpha(foreground, .75)
            if kind in {"gray", "filled"}:
                fill = alpha(fill, .75)
            elif kind == "tinted":
                fill = alpha(fill, .65)
    if field == 3:
        fill = [1, 0, 1, 1]
    if field == 4:
        fill = [1, .5, 0, 1]
    material_tint = None
    if kind == "prominentGlass":
        material_tint = background if enabled else rgba(140, 140, 140, 89) if dark else rgba(134, 134, 134, 115)
    elif kind == "prominentClearGlass":
        material_tint = base_background or secondary_fill
        if not enabled:
            material_tint = alpha(material_tint, .75)
        elif highlighted:
            material_tint = white_overlay(material_tint, .05) if dark else alpha(material_tint, .75)
    return {"foreground": foreground, "fill": fill, "materialTint": material_tint}


def delta(a, b):
    if a is None or b is None:
        return 0 if a is b else 1
    return max(abs(x - y) for x, y in zip(a, b))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).with_suffix(".json"))
    args = parser.parse_args()
    native = load("configuration.json.gz")
    comparisons = []
    mismatches = []
    def check(section, case, channel, actual, expected):
        result = {"section": section, "case": case, "channel": channel, "modeledProduction": actual,
                  "native": expected, "maxComponentDelta": delta(actual, expected)}
        comparisons.append(result)
        if result["maxComponentDelta"] > TOLERANCE:
            mismatches.append(result)
    for row in native["matrix"]:
        case = {key: row[key] for key in ("style", "mode", "size", "content", "state")}
        modeled = policy(row["style"], row["mode"], row["state"])
        if row["content"] in (1, 2, 3, 5):
            check("configuration.matrix", case, "titleColor", modeled["foreground"], row["titleColor"])
        if row["content"] in (3, 4, 5):
            check("configuration.matrix", case, "imageTint", modeled["foreground"], row["imageTint"])
    for row in native["custom"]:
        case = {key: row[key] for key in ("style", "mode", "field", "state")}
        modeled = policy(row["style"], row["mode"], row["state"], row["field"])
        check("configuration.custom", case, "titleColor", modeled["foreground"], row["metrics"]["titleColor"])
    for row in load("glass-state-summary.json")["rows"]:
        case = {key: row[key] for key in ("style", "mode", "state")}
        modeled = policy(row["style"], row["mode"], row["state"])
        material = row["material"].get("tintColor")
        check("glass.material", case, "materialTint", modeled["materialTint"], material.get("rgba") if material else None)
        check("glass.material", case, "backgroundFill", modeled["fill"], row["fill"].get("rgba"))
    by_case = collections.Counter((m["case"]["style"], m["case"]["mode"], m["case"]["state"], m["case"].get("field"), m["channel"]) for m in mismatches)
    source = ROOT / "UIKit/lib/UIButton.cpp"
    source_text = source.read_text()
    resolver_start = source_text.index("UIButtonConfiguration UIButton::resolvedConfiguration(")
    resolver_end = source_text.index("void UIButton::applyConfiguration()", resolver_start)
    resolver = "// Read-only source snapshot for state-audit.py; not built into NXKit.\n" + source_text[resolver_start:resolver_end]
    snapshot = Path(__file__).with_name("state-audit.resolver.cpp")
    report = {
        "scope": "Read-only source-policy analysis, not an executed NXKit state/raster/animation comparison",
        "source": str(source.relative_to(ROOT)), "sourceSHA256AtAnalysis": hashlib.sha256(source.read_bytes()).hexdigest(),
        "modeledResolverSnapshot": str(snapshot.relative_to(ROOT)),
        "modeledResolverSHA256": hashlib.sha256(snapshot.read_bytes()).hexdigest(),
        "sourceSnapshotMatchesCurrentResolver": snapshot.read_text() == resolver,
        "nativeInputs": {name: hashlib.sha256((NATIVE / name).read_bytes()).hexdigest() for name in ("configuration.json.gz", "glass-state-summary.json", "glass-state-extras.json", "semantics.json")},
        "componentTolerance": TOLERANCE,
        "comparisonCount": len(comparisons), "mismatchCount": len(mismatches),
        "mismatchGroups": [{"style": key[0], "mode": key[1], "state": key[2], "field": key[3], "channel": key[4], "count": value} for key, value in by_case.items()],
        "mismatches": mismatches,
        "excludedAbsentProperties": "titleColor without title; imageTint without image. Native leaves inactive properties at unrelated defaults.",
        "unmeasured": ["subtitle foreground", "activity/indicator foreground", "arbitrary combined classic state flags", "selection-update overrides", "physical press motion", "runtime rendering after callback reentrancy"],
    }
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    if not report["sourceSnapshotMatchesCurrentResolver"]:
        print("WARNING: current production resolver differs from the frozen modeled source snapshot; findings refer to the snapshot.")
    print(json.dumps({key: report[key] for key in ("comparisonCount", "mismatchCount", "mismatchGroups")}, indent=2))


if __name__ == "__main__":
    main()
