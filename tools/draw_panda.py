#!/usr/bin/env python3
"""Draws the animated idle panda (the same panda as the birthday greeting) and writes it as a GIF.

    python3 tools/draw_panda.py                    # -> docs/images/panda_idle.gif (64x64)
                                                   #    docs/images/panda_idle_preview.gif (4x)
                                                   #    docs/images/panda_poses.png
    python3 tools/gif_to_frames.py docs/images/panda_idle.gif --rest 66
                                                   # -> firmware/bag_clip/panda_anim.h

The panda looks around and blinks, waves, eats a stick of bamboo, stretches, hops, winks, hums, sneezes, gets dizzy, gets heart eyes and dozes off. Every pose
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


def bamboo(d, x0, y0, x1, y1, leaves=True):
    """A lit bamboo stick with a dark edge (so it shows over the white fur) and dark joints."""
    d.line([(x0, y0), (x1, y1)], fill=0, width=34)
    d.line([(x0, y0), (x1, y1)], fill=255, width=20)
    dx, dy = x1 - x0, y1 - y0
    length = math.hypot(dx, dy)
    px, py = -dy / length, dx / length
    n = max(1, int(length // 26))
    for i in range(1, n + 1):
        t = i / (n + 1)
        cx, cy = x0 + dx * t, y0 + dy * t
        d.line([(cx - px * 8, cy - py * 8), (cx + px * 8, cy + py * 8)], fill=0, width=4)
    if leaves:
        a0 = math.atan2(dy, dx)
        for ang, ln in ((-0.9, 30), (0.55, 26)):
            a = a0 + ang
            tip = (x1 + math.cos(a) * ln, y1 + math.sin(a) * ln)
            d.line([(x1, y1), tip], fill=0, width=17)
            d.line([(x1, y1), tip], fill=255, width=8)


def held_paw(d, x, y):
    """A round paw holding the stick: dark with a lit ring."""
    d.ellipse([x - 20, y - 20, x + 20, y + 20], fill=255)
    d.ellipse([x - 13, y - 13, x + 13, y + 13], fill=0)


def wave_paw(d, x, y):
    """A short arm from the right shoulder straight up to a round paw beside the face."""
    for width, fill in ((52, 255), (36, 0)):
        d.line([(208, 236), (x, y)], fill=fill, width=width)
    d.ellipse([x - 30, y - 30, x + 30, y + 30], fill=255)
    d.ellipse([x - 22, y - 22, x + 22, y + 22], fill=0)
    d.ellipse([x - 7, y - 12, x + 7, y + 2], fill=255)           # paw pad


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


def arm_up(d, side, x, y):
    """An arm from a shoulder (side -1 left, +1 right) straight up to a round paw at (x, y)."""
    sx = 48 if side < 0 else 208
    for width, fill in ((52, 255), (36, 0)):
        d.line([(sx, 236), (x, y)], fill=fill, width=width)
    d.ellipse([x - 30, y - 30, x + 30, y + 30], fill=255)
    d.ellipse([x - 22, y - 22, x + 22, y + 22], fill=0)


def note(d, x, y):
    """A lit music note (head, stem, flag) with its top-left near (x, y)."""
    d.ellipse([x, y + 30, x + 22, y + 46], fill=255)
    d.line([(x + 20, y + 38), (x + 20, y)], fill=255, width=6)
    d.line([(x + 20, y + 2), (x + 38, y + 14)], fill=255, width=7)


def puffs(d):
    """Three dark dashes flying out of the mouth: a sneeze."""
    for a, b in (((150, 176), (184, 170)), ((150, 184), (188, 190)), ((146, 192), (176, 208))):
        d.line([a, b], fill=0, width=7)


def pose(eyes="open", mouth="smile", wave=None, stick=None, zs=0, left=None, right=None,
         arms=None, notes=None, sneeze=False, dy=0):
    im = Image.new("L", (BIG, BIG), 0)
    d = ImageDraw.Draw(im)
    panda(d, eyes=eyes, mouth=mouth)
    for side, kind in ((-1, left), (1, right)):          # per-eye overrides
        if kind == "happy": happy_eye(d, side)
        elif kind == "closed": closed_eye(d, side)
        elif kind == "heart": heart_eye(d, side)
        elif isinstance(kind, tuple) and kind[0] == "dizzy": dizzy_eye(d, side, kind[1])
    if arms:                                              # both arms up (stretch)
        arm_up(d, -1, *arms[0]); arm_up(d, 1, *arms[1])
    if sneeze:
        puffs(d)
    if notes:
        note(d, *notes)
    if wave:                               # the paw raised beside the face
        wave_paw(d, *wave)
    if stick:                              # bamboo from the lower left up to the mouth
        bamboo(d, *stick)
        held_paw(d, stick[0] + (stick[2] - stick[0]) * 0.35, stick[1] + (stick[3] - stick[1]) * 0.35)
    for i in range(zs):                    # z's rising between the ears, where the cap sat
        s = (16, 18, 20)[i]
        zed(d, (98, 122, 148)[i], (34, 16, 0)[i], s)
    if dy:                                 # shift the whole panda up (dy < 0) or down
        shifted = Image.new("L", (BIG, BIG), 0)
        shifted.paste(im, (0, dy))
        im = shifted
    return im.resize((N, N), Image.LANCZOS).point(lambda v: 255 if v >= 128 else 0).convert("1")


def main():
    # unique poses (index = frame number in the header)
    poses = [
        pose(),                                                   # 0 idle
        pose(eyes="closed"),                                      # 1 blink
        pose(eyes="left"),                                        # 2 looks left
        pose(eyes="right"),                                       # 3 looks right
        pose(wave=(222, 150)),                                    # 4 wave, paw out
        pose(wave=(224, 112)),                                    # 5 wave, paw up
        pose(mouth="open", stick=(70, 256, 120, 180, False)),     # 6 bite (long stick)
        pose(mouth="chew", stick=(70, 256, 108, 200, False)),     # 7 chew (shorter)
        pose(eyes="closed", zs=1),                                # 8 sleep z
        pose(eyes="closed", zs=2),                                # 9 sleep zz
        pose(eyes="closed", zs=3),                                # 10 sleep zzz
        pose(left="happy", right="happy"),                        # 11 happy ^ ^
        pose(left="happy", right="happy", dy=-14),                # 12 happy, bounced up
        pose(right="closed"),                                     # 13 wink
        pose(left="happy", right="happy", notes=(104, 4)),        # 14 humming, note low
        pose(left="happy", right="happy", notes=(124, -8), dy=-6),  # 15 humming, note high
        pose(eyes="closed", mouth="open", arms=((22, 78), (234, 78))),  # 16 stretch and yawn
        pose(eyes="closed", mouth="open", dy=-10),                # 17 head back (about to sneeze)
        pose(eyes="closed", mouth="open", sneeze=True, dy=8),     # 18 ACHOO
        pose(left=("dizzy", 0), right=("dizzy", 0)),              # 19 dizzy
        pose(left=("dizzy", 150), right=("dizzy", 150)),          # 20 dizzy, turned
        pose(left="heart", right="heart"),                        # 21 heart eyes
        pose(left="heart", right="heart", dy=-14),                # 22 heart eyes, bounced
    ]
    # (pose, ms) - the order it plays in
    seq = [(0, 1600), (2, 700), (0, 300), (3, 700), (0, 400), (1, 150), (0, 700),
           (4, 220), (5, 220), (4, 220), (5, 220), (4, 220), (0, 800),
           (6, 350), (7, 300), (6, 300), (7, 300), (6, 350), (7, 400), (0, 1000),
           (1, 150), (0, 500), (1, 150), (0, 400),
           (0, 900), (16, 1100), (1, 250), (0, 800),                                   # stretch
           (11, 300), (12, 180), (11, 300), (12, 180), (11, 300), (0, 700),             # happy hop
           (0, 400), (13, 450), (0, 900),                                              # wink
           (14, 400), (15, 400), (14, 400), (15, 400), (14, 400), (15, 400), (0, 600),  # humming
           (0, 500), (17, 450), (18, 600), (1, 300), (0, 1000),                         # sneeze
           (19, 280), (20, 280), (19, 280), (20, 280), (19, 280), (20, 280), (0, 800),  # dizzy
           (0, 400), (21, 450), (22, 250), (21, 450), (22, 250), (21, 450), (0, 900),   # heart eyes
           (1, 150), (0, 500), (1, 150), (0, 400),                                      # drowsy blinks
           (1, 600), (8, 600), (9, 600), (10, 900), (8, 600), (9, 600), (10, 900), (1, 500)]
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
