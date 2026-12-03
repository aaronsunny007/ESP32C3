#!/usr/bin/env python3
"""Turns the preview program's output into PNG pictures of the clip's screen.

    cd tools/preview && ./build.sh && ./preview | python3 to_png.py out/

Each screen becomes out/<name>.png (blown up 4x, white on black like the real OLED), and
out/contact-sheet.png puts them all on one page with their names.
"""
import sys, os
from PIL import Image, ImageDraw

SCALE = 4
W, H = 128, 64


def read(stream):
    screens, name, rows = [], None, []
    for line in stream:
        line = line.rstrip("\n")
        if line.startswith("### "):
            if name:
                screens.append((name, rows))
            name, rows = line[4:], []
        elif line:
            rows.append(line)
    if name:
        screens.append((name, rows))
    return screens


def to_image(rows):
    img = Image.new("RGB", (W, H), (0, 0, 0))
    px = img.load()
    for y, row in enumerate(rows[:H]):
        for x, c in enumerate(row[:W]):
            if c == "#":
                px[x, y] = (220, 235, 255)      # the blue-white of the OLED
    return img.resize((W * SCALE, H * SCALE), Image.NEAREST)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "out"
    os.makedirs(out, exist_ok=True)
    screens = read(sys.stdin)
    images = []
    for name, rows in screens:
        img = to_image(rows)
        img.save(os.path.join(out, name + ".png"))
        images.append((name, img))
        print(name)
    # contact sheet: four across, with a caption under each
    cols = 4
    cw, ch = W * SCALE + 16, H * SCALE + 30
    rowsn = (len(images) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * cw, rowsn * ch), (16, 16, 20))
    draw = ImageDraw.Draw(sheet)
    for i, (name, img) in enumerate(images):
        x, y = (i % cols) * cw + 8, (i // cols) * ch + 8
        sheet.paste(img, (x, y))
        draw.text((x, y + H * SCALE + 4), name[:30], fill=(190, 190, 200))
    sheet.save(os.path.join(out, "contact-sheet.png"))
    print(f"{len(images)} screens -> {out}/")


if __name__ == "__main__":
    main()
