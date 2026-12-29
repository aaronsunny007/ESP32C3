#!/usr/bin/env python3
"""Draws the Flipper-style ghost mascot as a 32x32 1-bit sprite.

Outputs (in tools/mascot/):
  mascot.png  the sprite scaled 4x with nearest-neighbour, for looking at
  mascot.xbm  a standard XBM C array, ready to import into Lopaka

Black background (0), white foreground (255), no anti-aliasing (mode "1").
The ASCII preview is printed to the terminal so the silhouette can be checked.

Usage: python3 tools/make_mascot.py
Needs Pillow (pip install pillow).
"""
import os
from PIL import Image, ImageDraw

W = H = 32
WHITE, BLACK = 255, 0
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "mascot")
NAME = "mascot"


def draw_ghost() -> Image.Image:
    img = Image.new("1", (W, H), BLACK)
    d = ImageDraw.Draw(img)

    # Antenna: a short stalk with a ball on top.
    d.line([(16, 6), (16, 2)], fill=WHITE)
    d.ellipse([(14, 0), (18, 3)], fill=WHITE)

    # Body: a round dome, straight sides, and a scalloped (wavy) hem.
    d.ellipse([(4, 6), (27, 25)], fill=WHITE)            # dome
    d.rectangle([(4, 15), (27, 23)], fill=WHITE)         # straight sides
    for x0 in (4, 11, 18):                               # three hem bumps
        d.ellipse([(x0, 19), (x0 + 9, 27)], fill=WHITE)
    d.rectangle([(4, 19), (27, 23)], fill=WHITE)         # fill the hem gaps
    # Cut the notches between the bumps back to black.
    for x in (10, 17):
        d.rectangle([(x, 25), (x, 27)], fill=BLACK)

    # Big rounded eyes: black holes with a white highlight dot each.
    d.ellipse([(8, 11), (14, 19)], fill=BLACK)
    d.ellipse([(17, 11), (23, 19)], fill=BLACK)
    d.point([(10, 13), (19, 13)], fill=WHITE)

    return img


def to_xbm(img: Image.Image, name: str) -> str:
    """Standard XBM: bit 0 of each byte is the leftmost pixel of the row."""
    bytes_per_row = (W + 7) // 8
    lines = [f"#define {name}_width {W}", f"#define {name}_height {H}",
             f"static unsigned char {name}_bits[] = {{"]
    values = []
    for y in range(H):
        for bx in range(bytes_per_row):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < W and img.getpixel((x, y)):
                    byte |= 1 << bit
            values.append(f"0x{byte:02x}")
    for i in range(0, len(values), 12):
        lines.append("  " + ", ".join(values[i:i + 12]) + ("," if i + 12 < len(values) else ""))
    lines.append("};")
    return "\n".join(lines) + "\n"


def ascii_preview(img: Image.Image) -> str:
    rows = []
    for y in range(H):
        rows.append("".join("##" if img.getpixel((x, y)) else ".." for x in range(W)))
    return "\n".join(rows)


def main() -> None:
    os.makedirs(OUT_DIR, exist_ok=True)
    img = draw_ghost()

    png_path = os.path.join(OUT_DIR, f"{NAME}.png")
    img.resize((W * 4, H * 4), Image.NEAREST).save(png_path)

    xbm_path = os.path.join(OUT_DIR, f"{NAME}.xbm")
    with open(xbm_path, "w") as f:
        f.write(to_xbm(img, NAME))

    print(ascii_preview(img))
    print(f"\nwrote {png_path}\nwrote {xbm_path}")


if __name__ == "__main__":
    main()
