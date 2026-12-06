"""Track the shared panel marker in native and NXKit presentation recordings."""

import argparse
import csv
import json
from pathlib import Path
import re
import subprocess
import tempfile

import numpy as np


def marker_bounds(frame):
    r, g, b = frame.transpose(2, 0, 1).astype(np.int16)
    mask = (r > 175) & (r - g > 85) & (r - b > 55) & (b - g > 15)
    ys, xs = np.where(mask)
    if len(xs) < 3:
        return None
    return (int(xs.min()), int(ys.min()), int(xs.max() + 1), int(ys.max() + 1))


def trace(video, width, height, start, end):
    filter_chain = f"trim=start={start}:end={end},scale={width}:{height},format=rgb24,showinfo"
    command = ["ffmpeg", "-hide_banner", "-loglevel", "info", "-copyts", "-ss", str(start), "-i", str(video),
               "-vf", filter_chain, "-fps_mode", "passthrough", "-f", "rawvideo", "-"]
    rows = []
    with tempfile.TemporaryFile() as log:
        process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=log)
        with process.stdout as stream:
            while data := stream.read(width * height * 3):
                frame = np.frombuffer(data, np.uint8).reshape((height, width, 3))
                rows.append(marker_bounds(frame))
        code = process.wait()
        log.seek(0)
        output = log.read().decode()
    if code != 0:
        raise RuntimeError(output)
    timestamps = re.findall(r"\bpts_time:([\d.]+)", output)
    return zip(timestamps, rows, strict=True)


def stills(directory, width, height):
    manifest = json.loads((directory / "manifest.json").read_text())
    for test in manifest:
        for attachment in test["attachments"]:
            name = attachment["suggestedHumanReadableName"].split("_", 1)[0]
            filename = directory / attachment["exportedFileName"]
            if filename.suffix != ".png" or not name.endswith(("-open", "-expanded", "-pull-cancelled", "-pull-released")):
                continue
            rgb = subprocess.check_output(["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(filename),
                                           "-vf", f"scale={width}:{height}", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
            yield name, marker_bounds(np.frombuffer(rgb, np.uint8).reshape((height, width, 3)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="simctl mp4 or exported xcresult attachments directory")
    parser.add_argument("output", type=Path)
    parser.add_argument("--size", type=int, nargs=2, default=(402, 874))
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float, default=600)
    args = parser.parse_args()
    width, height = args.size
    rows = stills(args.input, width, height) if args.input.is_dir() else trace(args.input, width, height, args.start, args.end)
    with args.output.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["case_or_video_seconds", "left", "top", "right", "bottom"])
        for moment, bounds in rows:
            writer.writerow([moment, *(bounds or ("", "", "", ""))])


if __name__ == "__main__":
    main()
