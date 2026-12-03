"""Measure the dominant bright Glass silhouette in each recorded video frame."""

import argparse
from collections import deque
import csv
from pathlib import Path
import re
import subprocess
import tempfile


def measure(frame, width, height, threshold, rows):
    remaining = bytearray(value >= threshold for value in frame)
    biggest = (0, 0, 0, 0, 0)
    widest = (0,) * len(rows)
    for position in range(len(remaining)):
        if not remaining[position]:
            continue
        remaining[position] = 0
        points = deque([position])
        left = top = width + height
        right = bottom = area = 0
        sections = {row: [width, -1] for row in rows}
        while points:
            pixel = points.popleft()
            y, x = divmod(pixel, width)
            left, right = min(left, x), max(right, x)
            top, bottom = min(top, y), max(bottom, y)
            area += 1
            if (section := sections.get(y)) is not None:
                section[0] = min(section[0], x)
                section[1] = max(section[1], x)
            neighbors = (
                pixel - 1 if x else -1,
                pixel + 1 if x + 1 < width else -1,
                pixel - width if y else -1,
                pixel + width if y + 1 < height else -1,
            )
            for neighbor in neighbors:
                if neighbor >= 0 and remaining[neighbor]:
                    remaining[neighbor] = 0
                    points.append(neighbor)
        if area > biggest[0]:
            biggest = (area, left, top, right + 1, bottom + 1)
            widest = tuple(max(0, last - first + 1) for first, last in sections.values())
    return biggest, widest


def capture(args):
    # Decode once and keep the real presentation timestamps. CFR conversion
    # would invent repeated frames across pauses in simctl's VFR recording.
    x, y, width, height = args.crop
    section_rows = [row - y for row in args.section_y]
    chain = (f"trim=start={args.start}:end={args.end},scale={args.screen_width}:-2,"
             f"crop={width}:{height}:{x}:{y},format=gray,showinfo")
    command = [
        "ffmpeg", "-hide_banner", "-loglevel", "info", "-copyts",
        "-ss", str(args.start), "-i", str(args.video),
        "-vf", chain, "-fps_mode", "passthrough", "-f", "rawvideo", "-",
    ]
    with tempfile.TemporaryFile() as log:
        process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=log)
        boxes = []
        with process.stdout as stream:
            while frame := stream.read(width * height):
                if len(frame) != width * height:
                    raise RuntimeError("FFmpeg returned a partial video frame")
                box, sections = measure(frame, width, height, args.threshold, section_rows)
                area, left, top, right, bottom = box
                ink_pixels = sum(
                    frame[row * width + col] < args.ink_threshold
                    for row in range(max(top, args.ink_min_y - y), bottom)
                    for col in range(left, right)
                )
                bounds = (left + x, top + y, right - left, bottom - top, area, ink_pixels) if area else (0,) * 6
                boxes.append((*bounds, *sections))
        result = process.wait()
        log.seek(0)
        output = log.read().decode()
        if result:
            raise RuntimeError(output)
    timestamps = re.findall(r"\bpts_time:([\d.]+)", output)
    if len(timestamps) != len(boxes):
        raise RuntimeError("Frame count and recorded timestamps differ")
    return zip(timestamps, boxes, strict=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("video", type=Path)
    parser.add_argument("csv", type=Path)
    parser.add_argument("--start", type=float, required=True)
    parser.add_argument("--end", type=float, required=True)
    parser.add_argument("--screen-width", type=int, default=402)
    parser.add_argument("--crop", type=int, nargs=4, default=(0, 56, 402, 295),
                        metavar=("X", "Y", "WIDTH", "HEIGHT"))
    parser.add_argument("--threshold", type=int, default=245)
    parser.add_argument("--ink-threshold", type=int, default=168)
    parser.add_argument("--ink-min-y", type=int, default=110)
    parser.add_argument("--section-y", action="append", type=int, default=[], metavar="Y",
                        help="Measure the silhouette's horizontal span at this screen ordinate")
    args = parser.parse_args()
    with args.csv.open("w", newline="") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(["frame", "video_seconds", "clip_ms", "x", "y", "width", "height",
                         "bright_pixels", "dark_pixels_below_source",
                         *(f"span_y{row}" for row in args.section_y)])
        for index, (timestamp, box) in enumerate(capture(args), start=1):
            writer.writerow([index, timestamp, round((float(timestamp) - args.start) * 1000, 2), *box])


if __name__ == "__main__":
    main()
