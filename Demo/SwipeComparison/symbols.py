"""Measure the trash glyph in the recorded 3x pixels near the end of reveal."""
import csv
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont


def crops(movie, indices):
    selection = "+".join(f"eq(n,{n})" for n in indices)
    # Rightmost 120 pt covers the widest button including its edge inset.
    command = ["ffmpeg", "-loglevel", "error", "-i", movie,
               "-vf", f"select='{selection}',crop=360:1404:iw-360:480,setpts=N",
               "-fps_mode", "passthrough", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"]
    raw = subprocess.check_output(command)
    stride = 360 * 1404 * 3
    if len(raw) != stride * len(indices):
        raise ValueError(f"Missing symbol frame in {movie}")
    return {n: Image.frombytes("RGB", (360, 1404), raw[i*stride:(i+1)*stride])
            for i, n in enumerate(sorted(indices))}


def glyph(image, inline):
    red, green, blue = image.split()
    left, top, right, bottom = ImageChops.subtract(red, blue).point(
        lambda p: 255 if p > 100 else 0).getbbox()
    x = left + (right-left)//4 if inline else (left+right)//2
    y = (top+bottom)//2
    # Stay inside the red background, excluding the inline title.
    window = (left+30, y-27, left+90, y+27) if inline else (x-36, y-36, x+36, y+36)
    l, t, r, b = green.crop(window).point(lambda p: 255 if p > 160 else 0).getbbox()
    return round((r-l)/3, 2), round((b-t)/3, 2)


def compare(native, portable, output):
    with (output / "frames.csv").open() as stream:
        samples = list(csv.DictReader(stream))
    rows = [(44, 200), (64, 244), (100, 0), (160, 308)]
    targets = [min((s for s in samples if s["case"] == f"{h}pt"),
                   key=lambda s: abs(int(s["UIKitMs"])-400)) for h, _ in rows]
    sheet = Image.new("RGB", (900, 1230), "#edf0f4")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 22)
    for col, (name, movie) in enumerate([("UIKit", native), ("NXKit", portable)]):
        frames = [int(s[name+"Frame"]) for s in targets]
        images = crops(movie, frames)
        x, y = 110+col*390, 52
        draw.text((x, 12), name, fill="#233042", font=font)
        for frame, (h, offset) in zip(frames, rows):
            mid = (offset+h//2)*3
            half = min(h, 80)*3//2
            image = images[frame].crop((0, mid-half, 360, mid+half))
            width, height = glyph(image, h == 44)
            print(name, h, frame, width, height)
            sheet.paste(image, (x, y))
            if not col:
                draw.text((8, y+half-12), f"{h} pt", fill="#233042", font=font)
            y += image.height+6
            draw.text((x, y), f"{width:g} × {height:g} pt", fill="#233042", font=font)
            y += 42
    sheet.crop((0, 0, sheet.width, y)).save(output / "glyphs.png")


if __name__ == "__main__":
    compare(*map(Path, sys.argv[1:]))
