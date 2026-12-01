#!/usr/bin/env python3
"""Draws the panda's hats for the idle screen and writes firmware/bag_clip/outfit_img.h.

The panda's hats:

  sprout, cap, chef, sunhat, party, beanie, flower, maple, icecream

Which one is worn when (time of day, season, odd/even week) is decided by the table in
firmware/bag_clip/pet.cpp (outfitNow); the night is the sleep cap that is already part of the
sleeping panda.

Each hat is 24x16 pixels and is drawn on the panda's head, between the ears. Every hat
has two layers: LIT (the white pixels) and CLEAR (a slightly bigger silhouette, drawn black
first so the ears and fur don't show through).

HOW TO EDIT: change the draw_* functions below, run from the repository folder
    python3 tools/make_panda_outfits.py
and flash again. Check docs/images/panda_outfits_preview.png first. To add a hat, add a
draw_ function and a line in OUTFITS here, then an OUTFIT_ constant in pet.h/pet.cpp.
Needs Pillow (pip install pillow).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from PIL import Image, ImageDraw, ImageFilter
from make_oled_panda import panda

ROOT = Path(__file__).resolve().parent.parent
OUT_H = ROOT / "firmware" / "bag_clip" / "outfit_img.h"
IDS_H = ROOT / "firmware" / "bag_clip" / "outfit_ids.h"
PREVIEW = ROOT / "docs" / "images" / "panda_outfits_preview.png"
W, H = 24, 16        # a hat; it sits at x=20, y=1 of the 64x64 panda
S = 4                # drawn 4x bigger, then shrunk with a threshold
HAT_X, HAT_Y = 20, 1


def canvas():
    im = Image.new("L", (W * S, H * S), 0)
    return im, ImageDraw.Draw(im)


def draw_sprout(d):
    d.line([(12 * S, 15 * S), (12 * S, 8 * S)], fill=255, width=2 * S)             # stem
    d.ellipse([3 * S, 2 * S, 12 * S, 9 * S], fill=255)                            # left leaf
    d.ellipse([12 * S, 0 * S, 21 * S, 7 * S], fill=255)                           # right leaf
    d.line([(5 * S, 7 * S), (11 * S, 8 * S)], fill=0, width=S // 2)               # veins
    d.line([(14 * S, 5 * S), (19 * S, 3 * S)], fill=0, width=S // 2)


def draw_cap(d):
    d.pieslice([4 * S, 1 * S, 20 * S, 17 * S], 180, 360, fill=255)                # dome
    d.rectangle([4 * S, 8 * S, 20 * S, 9 * S + S // 2], fill=255)
    d.rectangle([13 * S, 9 * S, 24 * S - 1, 11 * S], fill=255)                    # brim to the right
    d.rectangle([4 * S, 6 * S, 20 * S, 7 * S], fill=0)                            # dark band
    d.ellipse([11 * S, 0 * S, 13 * S, 2 * S], fill=255)                           # button


def draw_chef(d):
    for cx, cy, r in ((7, 6, 4), (12, 4, 5), (17, 6, 4)):                         # puffy top
        d.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=255)
    d.rectangle([6 * S, 7 * S, 18 * S, 14 * S], fill=255)                         # band
    d.line([(6 * S, 11 * S), (18 * S, 11 * S)], fill=0, width=S // 2)            # fold line


def draw_sunhat(d):
    d.ellipse([0 * S, 9 * S, 24 * S - 1, 15 * S], fill=255)                       # wide brim
    d.pieslice([5 * S, 1 * S, 19 * S, 15 * S], 180, 360, fill=255)                # crown
    d.rectangle([5 * S, 8 * S, 19 * S, 11 * S], fill=255)
    d.rectangle([5 * S, 8 * S, 19 * S, 9 * S + S // 2], fill=0)                   # dark ribbon
    d.line([(2 * S, 12 * S), (22 * S, 12 * S)], fill=0, width=S // 2)             # brim edge line


def draw_party(d):
    d.polygon([(12 * S, 2 * S), (4 * S, 15 * S), (20 * S, 15 * S)], fill=255)     # cone
    for k in (6, 10):                                                             # stripes
        d.line([(((12 - (k - 2) * 0.6) * S), k * S), (((12 + (k - 2) * 0.6) * S), k * S)], fill=0, width=S // 2)
    d.ellipse([9 * S, 0 * S, 15 * S, 5 * S], fill=255)                            # pompom


# The next four are drawn pixel by pixel at 1x (native=True): shapes this small turn to mush
# when drawn big and shrunk. "rows" lists are (y, first lit x, last lit x).
def rows(d, spans, fill=255):
    for y, x0, x1 in spans:
        d.line([(x0, y), (x1, y)], fill=fill)


def draw_beanie(d):
    d.ellipse([10, 0, 13, 3], fill=255)                                           # pompom
    rows(d, [(4, 8, 15), (5, 6, 17), (6, 5, 18), (7, 4, 19), (8, 4, 19), (9, 4, 19),
             (11, 3, 20), (12, 3, 20), (13, 3, 20)])                              # dome, then the folded band
    for x in (6, 9, 12, 15, 18):                                                  # knitting ribs
        d.point((x, 12), fill=0)
        d.point((x, 13), fill=0)


def draw_flower(d):
    for cx, cy in ((11.5, 2.5), (16, 5.5), (14.5, 10), (8.5, 10), (7, 5.5)):      # five round petals
        d.ellipse([cx - 2.6, cy - 2.6, cx + 2.6, cy + 2.6], fill=255)
    d.ellipse([10, 4.5, 13, 7.5], fill=0)                                         # dark middle
    d.point((11, 6), fill=255)


def draw_maple(d):
    half = [1, 2, 3, 2, 5, 7, 6, 8, 6, 3, 1]                                      # half width per row, from the tip
    rows(d, [(y, 12 - h, 11 + h) for y, h in enumerate(half)])
    rows(d, [(y, 11, 12) for y in range(11, 15)])                                 # stem
    for y in range(3, 10):                                                        # a dark vein down the middle
        d.point((11, y), fill=0)


def draw_icecream(d):
    d.ellipse([10, 0, 13, 3], fill=255)                                           # cherry
    d.ellipse([5, 3, 18, 10], fill=255)                                           # scoop
    rows(d, [(10, 6, 17), (11, 7, 16), (12, 8, 15), (13, 9, 14), (14, 10, 13), (15, 11, 12)])   # cone, point down
    for x, y in ((8, 11), (10, 11), (12, 12), (14, 11), (11, 13), (13, 13)):      # waffle
        d.point((x, y), fill=0)
    d.line([(7, 9), (10, 9)], fill=0)                                             # a drip line under the scoop
    d.line([(13, 9), (16, 9)], fill=0)


# name, drawing, comment (the order is the OUTFIT_ numbers: 0 = none, 1.. below)
OUTFITS = [("SPROUT", draw_sprout, 0), ("CAP", draw_cap, 3), ("CHEF", draw_chef, 0),
           ("SUNHAT", draw_sunhat, 0), ("PARTY", draw_party, 0),
           ("BEANIE", draw_beanie, 2, True), ("FLOWER", draw_flower, 1, True), ("MAPLE", draw_maple, 1, True),
           ("ICECREAM", draw_icecream, 0, True)]   # last number: pixels to move down


def layers(fn, dy, native=False):
    from PIL import ImageChops
    if native:                                  # drawn pixel by pixel at 1x
        lit = Image.new("L", (W, H), 0)
        fn(ImageDraw.Draw(lit))
        lit = lit.point(lambda v: 255 if v >= 128 else 0)
        if dy:
            lit = ImageChops.offset(lit, 0, dy)
    else:
        im, d = canvas()
        fn(d)
        if dy:
            im = ImageChops.offset(im, 0, dy * S)
        lit = im.resize((W, H), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)
    clear = lit.filter(ImageFilter.MaxFilter(3))                    # 1 px bigger on every side
    return lit.convert("1"), clear.convert("1")


def bytes_of(img):
    px, rows = img.load(), []
    for y in range(H):
        row = []
        for xb in range(0, W, 8):
            b = 0
            for bit in range(8):
                if px[xb + bit, y]:
                    b |= 0x80 >> bit
            row.append(f"0x{b:02X}")
        rows.append("  " + ", ".join(row) + ",")
    return rows


def main():
    lits, clears = zip(*(layers(fn, *rest) for _, fn, *rest in OUTFITS))
    out = ["// The panda's hats (24x16, drawn at x=20, y=1 of the 64x64 panda). GENERATED by",
           "// tools/make_panda_outfits.py: edit the drawings there, run it, and flash again.",
           "#pragma once", "",
           f"#define OUTFIT_W {W}", f"#define OUTFIT_H {H}", f"#define OUTFIT_X {HAT_X}", f"#define OUTFIT_Y {HAT_Y}",
           f"#define OUTFIT_HATS {len(OUTFITS)}   // hats 0..{len(OUTFITS) - 1} (outfit number = hat + 1)", ""]
    for arr, name, imgs in (("OUTFIT_LIT", "lit pixels", lits), ("OUTFIT_CLEAR", "black silhouette under the hat", clears)):
        out.append(f"// {name}, 1 bit per pixel, rows MSB-first; one hat after the other, in this order: "
                   + ", ".join(n.lower() for n, *_ in OUTFITS))
        out.append(f"const uint8_t {arr}[OUTFIT_HATS][{W // 8 * H}] PROGMEM = {{")
        for (n, *_), im in zip(OUTFITS, imgs):
            out.append(f"  {{ // {n.lower()}")
            out += ["  " + r for r in bytes_of(im)]
            out.append("  },")
        out.append("};\n")
    OUT_H.write_text("\n".join(out))
    ids = ["// Outfit numbers (0 = no hat). GENERATED by tools/make_panda_outfits.py, with outfit_img.h.",
           "#pragma once", ""]
    ids += [f"#define OUTFIT_{n} {i + 1}" for i, (n, *_) in enumerate(OUTFITS)]
    IDS_H.write_text("\n".join(ids) + "\n")
    # preview: the panda wearing each hat, 4x
    PREVIEW.parent.mkdir(exist_ok=True)
    sheet = Image.new("L", (len(OUTFITS) * 68 * 4, 64 * 4), 60)
    for i, (lit, clear) in enumerate(zip(lits, clears)):
        big = Image.new("L", (256, 256), 0)
        panda(ImageDraw.Draw(big))
        p = big.resize((64, 64), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)
        p.paste(0, (HAT_X, HAT_Y), clear.convert("L"))
        p.paste(255, (HAT_X, HAT_Y), lit.convert("L"))
        sheet.paste(p.resize((256, 256), Image.NEAREST), (i * 68 * 4, 0))
    sheet.save(PREVIEW)
    print(f"{len(OUTFITS)} hats -> {OUT_H.relative_to(ROOT)}, {PREVIEW.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
