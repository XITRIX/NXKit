#!/usr/bin/env python3
"""Compare matched 3x galleries without resizing or third-party Python modules.

Usage: python3 compare-gallery.py <native-directory> <portable-directory> <json>
PNG decoding uses ffmpeg. RGB errors are descriptive, not a pixel-identity test:
CoreText/Skia antialiasing and the portable glass optics remain different.
"""
import json
import hashlib
import pathlib
import statistics
import subprocess
import sys

WIDTH, HEIGHT = 1320, 2868
STYLES = ["plain", "tinted", "gray", "filled", "borderless", "bordered",
          "borderedTinted", "borderedProminent", "glass", "prominentGlass",
          "clearGlass", "prominentClearGlass"]
STATES = ["normal", "highlighted", "selected", "disabled"]


def decode(path):
    pixels = subprocess.check_output([
        "ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo",
        "-pix_fmt", "rgb24", "-threads", "1", "-"])
    if len(pixels) != WIDTH * HEIGHT * 3:
        raise ValueError(f"Expected {WIDTH}x{HEIGHT}: {path}")
    return pixels


def rectangle(pixels, x, y, width, height):
    return b"".join(pixels[((y + row) * WIDTH + x) * 3:
                           ((y + row) * WIDTH + x + width) * 3]
                    for row in range(height))


def mean_rgb(pixels):
    count = len(pixels) // 3
    return [round(sum(pixels[channel::3]) / count, 3) for channel in range(3)]


def main():
    native, portable, output = map(pathlib.Path, sys.argv[1:])
    rows, sources = [], {}
    for mode in ("light", "dark"):
        reference_path, actual_path = native / f"gallery-{mode}.png", portable / f"{mode}.png"
        sources[mode] = {"nativeSHA256": hashlib.sha256(reference_path.read_bytes()).hexdigest(),
                         "portableSHA256": hashlib.sha256(actual_path.read_bytes()).hexdigest()}
        reference, actual = decode(reference_path), decode(actual_path)
        for row, style in enumerate(STYLES):
            for column, state in enumerate(STATES):
                x, y = round((25 + column * 102) * 3), (110 + row * 58) * 3
                left = rectangle(reference, x, y, 252, 103)
                right = rectangle(actual, x, y, 252, 103)
                # Below the title baseline, safely inside each capsule.
                sample_x, sample_y = (67 + column * 102) * 3 - 8, (139 + row * 58) * 3 - 2
                rows.append({"appearance": mode, "style": style, "state": state,
                             "meanAbsoluteRGBError": round(sum(abs(a-b) for a, b in zip(left, right)) / len(left), 4),
                             "nativeBackgroundRGB": mean_rgb(rectangle(reference, sample_x, sample_y, 17, 5)),
                             "portableBackgroundRGB": mean_rgb(rectangle(actual, sample_x, sample_y, 17, 5))})
    flat = [row["meanAbsoluteRGBError"] for row in rows if row["style"] in STYLES[:8]]
    result = {"canvasPoints": [440, 956], "pixels": [WIDTH, HEIGHT], "scale": 3,
              "nativeRuntime": "iOS 27.0 (24A434)", "nativeSDK": "27.1",
              "portableBackend": "macOS headless Skia raster with Apple system font",
              "scope": "12 styles x 4 authored states x 2 appearances; system status bar excluded",
              "limitations": ["RGB differences describe this blank-background fixture, not every backdrop.",
                              "Glass renderer optics and platform antialiasing are approximate.",
                              "Authored highlighted state is not an OS-delivered physical touch."],
              "flatStyleMedianRGBError": round(statistics.median(flat), 4),
              "flatStyleMaximumRGBError": max(flat), "sources": sources, "buttons": rows}
    output.write_text(json.dumps(result, indent=2) + "\n")
    print(f"flat styles: median RGB error={result['flatStyleMedianRGBError']}, max={result['flatStyleMaximumRGBError']}")


if __name__ == "__main__":
    main()
