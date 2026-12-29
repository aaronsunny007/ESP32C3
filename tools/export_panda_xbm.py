#!/usr/bin/env python3
"""Exports every panda picture in the firmware as an XBM file (for Lopaka) plus a 4x PNG.

The pictures are read from firmware/bag_clip/*_img.h and panda_anim.h. Those are stored
MSB-first (leftmost pixel = top bit of each byte, Adafruit GFX drawBitmap format). XBM is
LSB-first (leftmost pixel = bit 0), so each byte is bit-reversed on the way out. Every file is
checked by decoding the XBM again and comparing it pixel by pixel with the source.

Output: tools/panda_xbm/<name>.xbm and <name>.png (4x, nearest-neighbour).

Usage: python3 tools/export_panda_xbm.py
Needs Pillow (pip install pillow).
"""
import os
import re
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "panda_xbm")

# (C array name, width, height, how many pictures, file-name prefix, names or None)
#   a 2D array (count > 1) holds count pictures one after another
SPECS = [
    ("firmware/bag_clip/greeting_img.h", "GREET_BDAY", 128, 64, 1, ["greet_bday"]),
    ("firmware/bag_clip/greeting_img.h", "GREET_FROM", 128, 64, 1, ["greet_from"]),
    ("firmware/bag_clip/greeting_img.h", "GREET_ANIM_DATA", 64, 64, 21,
     [f"greet_hat_off_{i:02d}" for i in range(1, 22)]),
    ("firmware/bag_clip/panda_anim.h", "PANDA_ANIM_FRAMES_DATA", 64, 64, 23,
     [f"idle_{i:02d}" for i in range(1, 24)]),
    ("firmware/bag_clip/mood_img.h", "MOOD_HAPPY", 64, 64, 1, ["mood_happy"]),
    ("firmware/bag_clip/mood_img.h", "MOOD_YAWN", 64, 64, 1, ["mood_yawn"]),
    ("firmware/bag_clip/mood_img.h", "MOOD_SLEEP", 64, 64, 1, ["mood_sleep"]),
    ("firmware/bag_clip/mood_img.h", "MOOD_HUNGRY", 64, 64, 1, ["mood_hungry"]),
    ("firmware/bag_clip/mood_img.h", "MOOD_EAT_A", 64, 64, 1, ["mood_eat_a"]),
    ("firmware/bag_clip/mood_img.h", "MOOD_EAT_B", 64, 64, 1, ["mood_eat_b"]),
    ("firmware/bag_clip/music_img.h", "MUSIC_PANDA_VIBE", 32, 32, 1, ["music_playing"]),
    ("firmware/bag_clip/music_img.h", "MUSIC_PANDA_WAIT", 32, 32, 1, ["music_paused"]),
    ("firmware/bag_clip/outfit_img.h", "OUTFIT_LIT", 24, 16, 3, ["hat_sprout_lit", "hat_cowboy_lit", "hat_party_lit"]),
    ("firmware/bag_clip/outfit_img.h", "OUTFIT_CLEAR", 24, 16, 3,
     ["hat_sprout_clear", "hat_cowboy_clear", "hat_party_clear"]),
]

HEX = re.compile(r"0x[0-9a-fA-F]+")


def read_array(path, name):
    """All byte values of the C array `name` in the header, in order."""
    with open(path, encoding="utf-8") as f:
        lines = f.readlines()
    start = next((i for i, l in enumerate(lines) if re.search(rf"\b{name}\s*\[", l) and "=" in l), None)
    if start is None:
        raise SystemExit(f"{path}: array {name} not found")
    values = []
    for line in lines[start:]:
        code = line.split("//", 1)[0]
        values += [int(t, 16) for t in HEX.findall(code)]
        if "};" in code:
            break
    return values


def bytes_per_row(w):
    return (w + 7) // 8


def to_pixels(src, w, h):
    """MSB-first rows -> list of rows of 0/1."""
    bpr = bytes_per_row(w)
    rows = []
    for y in range(h):
        row = []
        for x in range(w):
            byte = src[y * bpr + x // 8]
            row.append((byte >> (7 - x % 8)) & 1)
        rows.append(row)
    return rows


def to_xbm_bytes(rows, w):
    """LSB-first rows (bit 0 = leftmost pixel) for XBM."""
    out = []
    for row in rows:
        for bx in range(bytes_per_row(w)):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < w and row[x]:
                    byte |= 1 << bit
            out.append(byte)
    return out


def xbm_text(name, w, h, data):
    lines = [f"#define {name}_width {w}", f"#define {name}_height {h}",
             f"static unsigned char {name}_bits[] = {{"]
    items = [f"0x{b:02x}" for b in data]
    for i in range(0, len(items), 12):
        lines.append("  " + ", ".join(items[i:i + 12]) + ("," if i + 12 < len(items) else ""))
    lines.append("};")
    return "\n".join(lines) + "\n"


def decode_xbm(data, w, h):
    bpr = bytes_per_row(w)
    rows = []
    for y in range(h):
        row = []
        for x in range(w):
            row.append((data[y * bpr + x // 8] >> (x % 8)) & 1)
        rows.append(row)
    return rows


def main():
    os.makedirs(OUT, exist_ok=True)
    written = 0
    for rel, array, w, h, count, names in SPECS:
        src_all = read_array(os.path.join(HERE, "..", rel), array)
        per = bytes_per_row(w) * h
        if len(src_all) != per * count:
            raise SystemExit(f"{array}: expected {per * count} bytes, found {len(src_all)}")
        for i in range(count):
            name = names[i]
            src = src_all[i * per:(i + 1) * per]
            rows = to_pixels(src, w, h)
            xbm = to_xbm_bytes(rows, w)
            # self-check: the XBM must decode to the same pixels as the source
            if decode_xbm(xbm, w, h) != rows:
                raise SystemExit(f"{name}: XBM does not match the source picture")
            with open(os.path.join(OUT, f"{name}.xbm"), "w") as f:
                f.write(xbm_text(name, w, h, xbm))
            img = Image.new("1", (w, h), 0)
            img.putdata([255 if p else 0 for row in rows for p in row])
            img.resize((w * 4, h * 4), Image.NEAREST).save(os.path.join(OUT, f"{name}.png"))
            written += 1
    print(f"wrote {written} XBM files and {written} PNG previews to {OUT}")


if __name__ == "__main__":
    main()
