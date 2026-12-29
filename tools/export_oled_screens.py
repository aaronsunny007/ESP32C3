#!/usr/bin/env python3
"""Exports the panda display screens as XBM files for Lopaka, with 4x PNG and ASCII previews.

Input: the JSON written by phone-app-rn/scripts/dump-oled-screens.ts, which renders every
screen with the app's own OLED renderer (the same code the tests check against the firmware).

Output, in oled-screens/xbm/ (one set per screen, <name> from the dump):
  <name>.xbm   128x64 standard XBM (leftmost pixel = bit 0), ready to import into Lopaka
  <name>.png   4x nearest-neighbour preview, 512x256
  previews.txt the 1-bit ASCII preview of every screen ("##" = lit pixel)

Every XBM is decoded again and compared pixel by pixel with the dump before it is written.

Usage:
  node <scratch>/dump.cjs <scratch>/screens.json        (see dump-oled-screens.ts)
  python3 tools/export_oled_screens.py <scratch>/screens.json
Needs Pillow (pip install pillow).
"""
import json
import os
import re
import sys

from PIL import Image

W, H = 128, 64
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "oled-screens", "xbm")


def to_xbm(name: str, px: list) -> str:
    """Standard XBM: bit 0 of each byte is the leftmost pixel of the row."""
    bytes_per_row = (W + 7) // 8
    values = []
    for y in range(H):
        for bx in range(bytes_per_row):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if px[y * W + x]:
                    byte |= 1 << bit
            values.append(f"0x{byte:02x}")
    lines = [f"#define {name}_width {W}", f"#define {name}_height {H}",
             f"static unsigned char {name}_bits[] = {{"]
    for i in range(0, len(values), 12):
        lines.append("  " + ", ".join(values[i:i + 12]) + ("," if i + 12 < len(values) else ""))
    lines.append("};")
    return "\n".join(lines) + "\n"


def decode_xbm(text: str) -> list:
    """Reads back the bits of an XBM written by to_xbm, in row-major 0/1 order."""
    w = int(re.search(r"_width (\d+)", text).group(1))
    h = int(re.search(r"_height (\d+)", text).group(1))
    data = [int(v, 16) for v in re.findall(r"0x([0-9a-f]{2})", text)]
    bpr = (w + 7) // 8
    assert len(data) == bpr * h, "byte count does not match the size"
    return [(data[y * bpr + x // 8] >> (x % 8)) & 1 for y in range(h) for x in range(w)]


def ascii_preview(px: list) -> str:
    return "\n".join("".join("##" if px[y * W + x] else ".." for x in range(W)) for y in range(H))


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 tools/export_oled_screens.py <screens.json>")
    with open(sys.argv[1], encoding="utf-8") as f:
        screens = json.load(f)
    os.makedirs(OUT, exist_ok=True)

    previews = []
    for name, px in screens.items():
        assert len(px) == W * H, f"{name}: expected {W * H} pixels, got {len(px)}"
        xbm = to_xbm(name, px)
        assert decode_xbm(xbm) == [1 if p else 0 for p in px], f"{name}: XBM does not match the render"
        with open(os.path.join(OUT, f"{name}.xbm"), "w") as f:
            f.write(xbm)
        img = Image.new("1", (W, H))
        img.putdata([255 if p else 0 for p in px])
        img.resize((W * 4, H * 4), Image.NEAREST).save(os.path.join(OUT, f"{name}.png"))
        previews.append(f"=== {name} ===\n{ascii_preview(px)}\n")

    with open(os.path.join(OUT, "previews.txt"), "w") as f:
        f.write("\n".join(previews))
    print(f"wrote {len(screens)} screens to {os.path.normpath(OUT)} (xbm, png, previews.txt)")


if __name__ == "__main__":
    main()
