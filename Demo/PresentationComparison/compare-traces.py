"""Match recorded native and NXKit marker frames at their relative timestamps."""

import argparse
from bisect import bisect_left
import csv
from pathlib import Path


def load(path, start, duration):
    with path.open(newline="") as stream:
        return [
            (float(row["case_or_video_seconds"]) - start,
             tuple(int(row[key]) for key in ("left", "top", "right", "bottom")) if row["left"] else None)
            for row in csv.DictReader(stream)
            if start <= float(row["case_or_video_seconds"]) <= start + duration
        ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("nxkit", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--native-start", type=float, required=True)
    parser.add_argument("--nxkit-start", type=float, required=True)
    parser.add_argument("--duration", type=float, required=True)
    parser.add_argument("--max-frame-gap-ms", type=float, default=17)
    args = parser.parse_args()
    native = load(args.native, args.native_start, args.duration)
    nxkit = load(args.nxkit, args.nxkit_start, args.duration)
    nxkit_times = [pts for pts, _ in nxkit]
    if not native or not nxkit:
        parser.error("Both windows must include recorded frames")

    with args.output.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["native_ms", "nxkit_ms", "frame_gap_ms", "native_left", "native_top",
                         "native_right", "native_bottom", "nxkit_left", "nxkit_top", "nxkit_right",
                         "nxkit_bottom", "left_delta", "top_delta", "right_delta", "bottom_delta"])
        for moment, nbox in native:
            nearest = bisect_left(nxkit_times, moment)
            candidates = nxkit[max(0, nearest - 1):min(nearest + 1, len(nxkit))]
            kit_moment, kbox = min(candidates, key=lambda frame: abs(frame[0] - moment))
            gap = abs(kit_moment - moment) * 1000
            if gap > args.max_frame_gap_ms:
                writer.writerow([round(moment * 1000, 3)])
                continue
            delta = [kit - reference for kit, reference in zip(kbox, nbox)] if nbox and kbox else [""] * 4
            writer.writerow([round(moment * 1000, 3), round(kit_moment * 1000, 3), round(gap, 3),
                             *(nbox or ([""] * 4)), *(kbox or ([""] * 4)), *delta])


if __name__ == "__main__":
    main()
