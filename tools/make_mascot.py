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


# The body is described with maths on pixel centres (x + 0.5, y + 0.5), so it is exactly
# mirror-symmetric about the middle of the 32 px width (x = 16).
HEAD_LEFT, HEAD_RIGHT = 4, 28   # the body covers columns 4..27
HEAD_TOP = 6                    # first row of the dome
CORNER_R = 6                    # radius of the rounded top corners, px
SIDE_BOTTOM = 22                # the straight sides end here; the hem starts
HEM_CENTRES = (8, 16, 24)       # three symmetric bumps, each 8 px wide
HEM_R = 4                       # bump radius, px
EYE_CENTRES = (11.5, 20.5)      # mirror pair, 7 px wide each
EYE_CY, EYE_RX, EYE_RY = 16.0, 3.5, 5.0   # 10 px tall (one more than before)
HIGHLIGHTS = ((9, 13), (22, 13))          # one white pixel inside each eye


def body_inside(px: float, py: float) -> bool:
    if py < HEAD_TOP or px < HEAD_LEFT or px > HEAD_RIGHT:
        return False
    if py <= SIDE_BOTTOM:
        # Rounded top corners: outside the quarter circle in the corner means empty.
        top_corner = HEAD_TOP + CORNER_R
        if py < top_corner:
            if px < HEAD_LEFT + CORNER_R:
                cx = HEAD_LEFT + CORNER_R
            elif px > HEAD_RIGHT - CORNER_R:
                cx = HEAD_RIGHT - CORNER_R
            else:
                return True
            return (px - cx) ** 2 + (py - top_corner) ** 2 <= CORNER_R ** 2
        return True
    return any((px - cx) ** 2 + (py - SIDE_BOTTOM) ** 2 <= HEM_R ** 2 for cx in HEM_CENTRES)


def eye_inside(px: float, py: float) -> bool:
    return any(((px - cx) / EYE_RX) ** 2 + ((py - EYE_CY) / EYE_RY) ** 2 <= 1 for cx in EYE_CENTRES)


def draw_ghost() -> Image.Image:
    img = Image.new("1", (W, H), BLACK)
    d = ImageDraw.Draw(img)

    # Antenna: a short stalk with a ball on top.
    d.line([(16, 6), (16, 2)], fill=WHITE)
    d.ellipse([(14, 0), (18, 3)], fill=WHITE)

    # Body: rounded dome, straight sides, three symmetric hem bumps.
    for y in range(H):
        for x in range(W):
            if body_inside(x + 0.5, y + 0.5):
                img.putpixel((x, y), WHITE)

    # Big rounded eyes (black), each with one white highlight pixel.
    for y in range(H):
        for x in range(W):
            if eye_inside(x + 0.5, y + 0.5):
                img.putpixel((x, y), BLACK)
    for x, y in HIGHLIGHTS:
        img.putpixel((x, y), WHITE)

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
