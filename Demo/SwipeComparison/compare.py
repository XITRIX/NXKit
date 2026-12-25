"""Pair recorded frames by elapsed presentation time after release motion starts."""
import csv
import statistics
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont
from frames import measure


def action_box(image, secondary):
    red, _, blue = image.split()
    delta = ImageChops.subtract(blue, red) if secondary else ImageChops.subtract(red, blue)
    return delta.point(lambda value: 255 if value > 45 else 0).getbbox()


def samples(movie):
    rows = [[] for _ in range(6)]
    overhang = []
    for values, image in measure(movie):
        row, frame, time, offset, left, width, _ = values
        # A horizontal scan of a capsule underestimates its width when
        # the centered caption shifts the symbol above the row midpoint.
        if row == 5:
            box = action_box(image, False)
            width = box[2] - box[0] if box else 0
        if row == 1 and offset is not None and offset > 0:
            box = action_box(image, True)
            if box:
                overhang.append(max(0, box[2] - offset))
        rows[row].append((time, frame, abs(offset) if offset is not None else None, width, image))
    print(movie, len(overhang), "visible secondary frames, maximum blue beyond marker edge",
          max(overhang, default=0), "pt")
    return rows


def segment(row, frames):
    # The probe travels 80 or 120 points, holds, then releases. Align after
    # the hold at the first displayed sample beyond its drag plateau.
    plateau = 95 if row == 1 else 55
    def passed(f):
        return f[3] >= 270 if row == 5 else f[2] and f[2] > plateau + 1
    anchor = next((i for i, f in enumerate(frames) if passed(f)), None)
    if anchor is None:
        raise ValueError(f"Missing reveal on row {row}. Check the gesture and the recorded device profile.")
    start = frames[anchor][0]
    if row == 5 and anchor:
        # Expansion can travel over 40 pt in one display interval. Estimate
        # the crossing time, but never synthesize or interpolate image data.
        t, _, _, width, _ = frames[anchor - 1]
        start = t + (start - t) * (270 - width) / (frames[anchor][3] - width)
        if start - t < frames[anchor][0] - start:
            anchor -= 1
    result = []
    for t, frame, dx, width, image in frames[anchor:]:
        if t - start > .55 or (result and t - start < result[-1][0]):
            break
        result.append((t - start, frame, dx, width, image))
    return result


def nearest(frames, t):
    return min(frames, key=lambda f: abs(f[0] - t))


def compare(native, portable, output):
    output.mkdir(parents=True, exist_ok=True)
    reference, sample = samples(native), samples(portable)
    sheet = Image.new("RGB", (964, 2800), "#edf0f4")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 17)
    draw.text((5, 12), "ms", fill="#233042", font=font)
    for x, name in [(64, "UIKit"), (512, "NXKit")]:
        draw.text((x, 12), name, fill="#233042", font=font)
    y = 44
    with (output / "frames.csv").open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["case", "UIKitFrame", "NXKitFrame", "UIKitMs", "NXKitMs", "UIKitTravel", "NXKitTravel",
                         "UIKitColorSpan", "NXKitColorSpan", "UIKitSecondWidth", "NXKitSecondWidth",
                         "UIKitSecondHeight", "NXKitSecondHeight"])
        for row, name in enumerate(["100pt", "leading", "44pt", "64pt", "160pt", "full"]):
            a = segment(row, reference[row])
            b = segment(row, sample[row])
            errors = []
            for ta, fa, xa, wa, ia in a:
                tb, fb, xb, wb, ib = nearest(b, ta)
                if abs(ta - tb) > .035:
                    continue
                secondary = [None] * 4
                if row == 1:
                    boxes = [action_box(image, True) or (0, 0, 0, 0) for image in (ia, ib)]
                    secondary = [box[d+2]-box[d] for d in (0, 1) for box in boxes]
                writer.writerow([name, fa, fb, round(ta*1000), round(tb*1000), xa, xb, wa, wb, *secondary])
                if xa is not None and xb is not None:
                    errors.append(abs(xa - xb))
            if errors:
                print(name, len(errors), 'samples, mean absolute row travel error', round(statistics.mean(errors), 2), 'pt')
            draw.text((64, y), name + "   /   " + ("full-swipe expansion" if row == 5 else "reveal"), font=font, fill="#233042")
            y += 28
            times = {0: [0, 67, 133, 250, 450], 1: [0, 33, 67, 100, 150, 233, 400],
                     5: [0, 17, 33, 50, 83, 150, 300]}
            for ms in times.get(row, [400]):
                draw.text((5, y+5), str(ms), font=font, fill="#233042")
                for x, frames in [(64, a), (512, b)]:
                    image = nearest(frames, ms/1000)[4]
                    sheet.paste(image, (x, y))
                y += image.height+4
    sheet.crop((0, 0, sheet.width, y+8)).save(output / "comparison.png")


if __name__ == "__main__":
    compare(*map(Path, sys.argv[1:]))
