#!/usr/bin/env python3
"""Draws the animated idle panda (the same panda as the birthday greeting) and writes it as a GIF.

    python3 tools/draw_panda.py                    # -> docs/images/panda_idle.gif (64x64)
                                                   #    docs/images/panda_idle_preview.gif (4x)
                                                   #    docs/images/panda_poses.png
    python3 tools/gif_to_frames.py docs/images/panda_idle.gif --rest 64
                                                   # -> firmware/bag_clip/panda_anim.h

The panda looks around and blinks, waves, yawns, stretches, hops, winks, hums, sneezes, gets dizzy, gets heart eyes and dozes off. Every pose
is drawn with panda() from tools/make_oled_panda.py (the greeting's panda) at 4x size and
shrunk to 64x64 with a threshold, so the idle screen and the greeting are the same panda.
Lit (white) pixels are the panda's white fur; black fur is unlit with a lit outline.

Needs Pillow:  pip install pillow
"""
import math
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from PIL import Image, ImageDraw
from make_oled_panda import panda

N = 64      # final size
BIG = 256   # drawing size (make_oled_panda's space)


# ---- paws: drawn pixel by pixel on the final 64x64 picture (not big and shrunk), so every edge
# is exactly one clean pixel. Solid white like the fur, with a black halo that separates them
# from the face and body, and a black pad.
def _capsule(d, a, b, w, fill):
    """A thick line with round ends from a to b, w pixels wide."""
    r = w / 2
    d.line([a, b], fill=fill, width=int(w))
    for x, y in (a, b):
        d.ellipse([x - r + 0.5, y - r + 0.5, x + r - 0.5, y + r - 0.5], fill=fill)


def arm64(im, shoulder, paw, w=7):
    """An arm from shoulder to paw (64x64 coordinates) with a round paw and a black pad."""
    d = ImageDraw.Draw(im)
    for width, fill in ((w + 4, 0), (w, 255)):
        _capsule(d, shoulder, paw, width, fill)
    x, y = paw
    pr = w / 2 + 2                                       # the paw is fatter than the arm
    for rr, fill in ((pr + 2, 0), (pr, 255)):
        d.ellipse([x - rr, y - rr, x + rr, y + rr], fill=fill)
    d.ellipse([x - 2, y - 1, x + 1, y + 2], fill=0)      # pad
    for dx in (-3, 0, 3):                                # three toes
        d.point((x + dx - (dx > 0) * 0, y - 3), fill=0)


def stick64(im, a, b, w=3):
    """A bamboo stick from a to b: solid, with a black joint line every few pixels."""
    d = ImageDraw.Draw(im)
    for width, fill in ((w + 4, 0), (w, 255)):
        _capsule(d, a, b, width, fill)
    n = 2
    for i in range(1, n + 1):
        t = i / (n + 1)
        x, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
        d.rectangle([x - 2, y - 2, x + 1, y + 1], fill=0)
        d.point((x - 1, y - 1), fill=255); d.point((x, y), fill=255)


def zed(d, x, y, s):
    w = max(4, int(s / 4))
    d.line([(x, y), (x + s, y), (x, y + s), (x + s, y + s)], fill=255, width=w, joint="curve")


def repatch(d, side):
    """Repaint one eye patch dark (side -1 = left, +1 = right) so a new eye can be drawn in it."""
    cx = 91 if side < 0 else 165
    d.ellipse([cx - 24, 128 - 30, cx + 24, 128 + 30], fill=0)


def happy_eye(d, side):
    cx = 91 if side < 0 else 165
    repatch(d, side)
    d.arc([cx - 13, 120, cx + 15, 144], 200, 340, fill=255, width=7)      # a lit ^


def closed_eye(d, side):
    cx = 91 if side < 0 else 165
    repatch(d, side)
    d.arc([cx - 13, 116, cx + 15, 138], 20, 160, fill=255, width=7)


def heart_eye(d, side):
    cx = 91 if side < 0 else 165
    repatch(d, side)
    d.ellipse([cx - 14, 112, cx, 128], fill=255)
    d.ellipse([cx, 112, cx + 14, 128], fill=255)
    d.polygon([(cx - 14, 124), (cx + 14, 124), (cx, 146)], fill=255)


def dizzy_eye(d, side, turn):
    cx = 91 if side < 0 else 165
    repatch(d, side)
    d.arc([cx - 16, 112, cx + 16, 144], turn, turn + 300, fill=255, width=6)
    d.arc([cx - 7, 121, cx + 7, 135], turn + 180, turn + 480, fill=255, width=5)


def note(d, x, y):
    """A lit music note (head, stem, flag) with its top-left near (x, y)."""
    d.ellipse([x, y + 30, x + 22, y + 46], fill=255)
    d.line([(x + 20, y + 38), (x + 20, y)], fill=255, width=6)
    d.line([(x + 20, y + 2), (x + 38, y + 14)], fill=255, width=7)


def puffs(d):
    """Three dark dashes flying out of the mouth: a sneeze."""
    for a, b in (((150, 176), (184, 170)), ((150, 184), (188, 190)), ((146, 192), (176, 208))):
        d.line([a, b], fill=0, width=7)


def pose(eyes="open", mouth="smile", zs=0, left=None, right=None, notes=None, sneeze=False, dy=0,
         arms=(), stick=None):
    im = Image.new("L", (BIG, BIG), 0)
    d = ImageDraw.Draw(im)
    panda(d, eyes=eyes, mouth=mouth)
    for side, kind in ((-1, left), (1, right)):          # per-eye overrides
        if kind == "happy": happy_eye(d, side)
        elif kind == "closed": closed_eye(d, side)
        elif kind == "heart": heart_eye(d, side)
        elif isinstance(kind, tuple) and kind[0] == "dizzy": dizzy_eye(d, side, kind[1])
    if sneeze:
        puffs(d)
    if notes:
        note(d, *notes)
    for i in range(zs):                    # z's rising between the ears, where the cap sat
        s = (16, 18, 20)[i]
        zed(d, (98, 122, 148)[i], (34, 16, 0)[i], s)
    if dy:                                 # shift the whole panda up (dy < 0) or down
        shifted = Image.new("L", (BIG, BIG), 0)
        shifted.paste(im, (0, dy))
        im = shifted
    small = im.resize((N, N), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0)
    if stick:                                  # bamboo from a paw up to the mouth
        stick64(small, *stick[:2])
        arm64(small, stick[2], stick[3])
    for shoulder, paw in arms:                 # arms: (shoulder, paw) in 64x64 coordinates
        arm64(small, shoulder, paw)
    return small.convert("1")


def main():
    # the pictures, by name (the order is the frame number in the header)
    P = {
        "idle": pose(),
        "blink": pose(eyes="closed"),
        "left": pose(eyes="left"),
        "right": pose(eyes="right"),
        "z1": pose(eyes="closed", zs=1),
        "z2": pose(eyes="closed", zs=2),
        "z3": pose(eyes="closed", zs=3),
        "happy": pose(left="happy", right="happy"),
        "happy_up": pose(left="happy", right="happy", dy=-14),
        "wink": pose(right="closed"),
        "hum_a": pose(left="happy", right="happy", notes=(104, 4)),
        "hum_b": pose(left="happy", right="happy", notes=(124, -8), dy=-6),
        "yawn": pose(eyes="closed", mouth="open"),
        "yawn_paw": pose(eyes="closed", mouth="open", arms=[((50, 64), (36, 47))]),     # paw over the mouth
        "wave_out": pose(arms=[((50, 64), (55, 46))]),
        "wave_up": pose(arms=[((50, 64), (56, 36))]),
        "stretch": pose(eyes="closed", mouth="open", arms=[((14, 64), (8, 40)), ((50, 64), (56, 40))]),
        "head_back": pose(eyes="closed", mouth="open", dy=-10),
        "achoo": pose(eyes="closed", mouth="open", sneeze=True, dy=8),
        "dizzy_a": pose(left=("dizzy", 0), right=("dizzy", 0)),
        "dizzy_b": pose(left=("dizzy", 150), right=("dizzy", 150)),
        "heart": pose(left="heart", right="heart"),
        "heart_up": pose(left="heart", right="heart", dy=-14),
    }
    poses = list(P.values())
    # (picture, ms) - the order it plays in. The nap stays last: ui.cpp needs the "zzz" step.
    seq = [("idle", 1600), ("left", 700), ("idle", 300), ("right", 700), ("idle", 400), ("blink", 150), ("idle", 700),
           ("wave_out", 220), ("wave_up", 220), ("wave_out", 220), ("wave_up", 220), ("wave_out", 220), ("idle", 800),   # wave
           ("blink", 150), ("idle", 500), ("blink", 150), ("idle", 400),
           ("yawn", 500), ("yawn_paw", 900), ("yawn", 300), ("blink", 250), ("idle", 800),      # yawn, paw over the mouth
           ("idle", 600), ("stretch", 1100), ("blink", 250), ("idle", 800),                    # stretch
           ("happy", 300), ("happy_up", 180), ("happy", 300), ("happy_up", 180), ("happy", 300), ("idle", 700),   # happy hop
           ("idle", 400), ("wink", 450), ("idle", 900),                                     # wink
           ("hum_a", 400), ("hum_b", 400), ("hum_a", 400), ("hum_b", 400), ("hum_a", 400), ("hum_b", 400), ("idle", 600),   # humming
           ("idle", 500), ("head_back", 450), ("achoo", 600), ("blink", 300), ("idle", 1000),   # sneeze
           ("dizzy_a", 280), ("dizzy_b", 280), ("dizzy_a", 280), ("dizzy_b", 280), ("dizzy_a", 280), ("dizzy_b", 280), ("idle", 800),   # dizzy
           ("idle", 400), ("heart", 450), ("heart_up", 250), ("heart", 450), ("heart_up", 250), ("heart", 450), ("idle", 900),         # heart eyes
           ("blink", 150), ("idle", 500), ("blink", 150), ("idle", 400),                    # drowsy blinks
           ("blink", 600), ("z1", 600), ("z2", 600), ("z3", 900), ("z1", 600), ("z2", 600), ("z3", 900), ("blink", 500)]   # nap
    seq = [(list(P).index(n), ms) for n, ms in seq]
    frames = [poses[i] for i, _ in seq]
    durs = [ms for _, ms in seq]
    out = os.path.join(os.path.dirname(__file__), "..", "docs", "images")
    os.makedirs(out, exist_ok=True)
    # disposal=1 and no optimisation so every GIF frame is a full picture
    pal = [f.convert("L") for f in frames]
    pal[0].save(os.path.join(out, "panda_idle.gif"), save_all=True, append_images=pal[1:],
                duration=durs, loop=0, disposal=1, optimize=False)
    big = [f.resize((N * 4, N * 4), Image.NEAREST).convert("L") for f in frames]
    big[0].save(os.path.join(out, "panda_idle_preview.gif"), save_all=True, append_images=big[1:],
                duration=durs, loop=0, disposal=1, optimize=False)
    sheet = Image.new("L", (len(poses) * (N + 4) * 3, N * 3), 60)
    for i, pz in enumerate(poses):
        sheet.paste(pz.resize((N * 3, N * 3), Image.NEAREST).convert("L"), (i * (N + 4) * 3, 0))
    sheet.save(os.path.join(out, "panda_poses.png"))
    print(f"{len(poses)} poses, {len(seq)} steps, {sum(durs) / 1000:.1f} s loop -> docs/images/panda_idle.gif")


if __name__ == "__main__":
    main()
