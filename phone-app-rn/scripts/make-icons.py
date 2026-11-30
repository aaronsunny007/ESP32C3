"""Draws the app icons from the clip's own idle panda (src/oled/assets.ts, frame 0),
printed like the app's block-print stamps: black ink for the patches and outline, the fur
left as bare cotton, on indigo cloth. Run: python3 scripts/make-icons.py"""
import base64, re
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
src = (ROOT / 'src/oled/assets.ts').read_text()
frames = base64.b64decode(re.search(r'export const PANDA_FRAMES = "([^"]+)"', src).group(1))
bits = frames[0:512]
W = H = 64
lit = [[bool(bits[y * 8 + (x >> 3)] & (0x80 >> (x & 7))) for x in range(W)] for y in range(H)]

# same rule as oledToInk in src/ui/pixels.ts
outside = [[False] * W for _ in range(H)]
stack = [(x, y) for x in range(W) for y in (0, H - 1)] + [(x, y) for y in range(H) for x in (0, W - 1)]
while stack:
    x, y = stack.pop()
    if not (0 <= x < W and 0 <= y < H) or outside[y][x] or lit[y][x]:
        continue
    outside[y][x] = True
    stack += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
def out(x, y):
    return not (0 <= x < W and 0 <= y < H) or outside[y][x]
ink = [[not outside[y][x] and (not lit[y][x] or any(out(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))))
        for x in range(W)] for y in range(H)]
fur = [[lit[y][x] and not ink[y][x] for x in range(W)] for y in range(H)]

# crop to the panda
ys = [y for y in range(H) if any(ink[y]) or any(fur[y])]
xs = [x for x in range(W) if any(ink[y][x] or fur[y][x] for y in range(H))]
x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1

INDIGO = (35, 60, 122, 255)
KORA = (244, 242, 236, 255)
INKC = (30, 27, 34, 255)
MADDER = (168, 50, 42, 150)

def draw_panda(img, box, mono=False):
    bx, by, bw = box
    s = bw / max(x1 - x0, y1 - y0)
    ox = bx + (bw - (x1 - x0) * s) / 2
    oy = by + (bw - (y1 - y0) * s) / 2
    d = ImageDraw.Draw(img, 'RGBA')
    sq = s * 0.9
    m = (s - sq) / 2
    def cell(x, y, color, off=0.0):
        px = ox + (x - x0) * s + m + off
        py = oy + (y - y0) * s + m + off * 0.7
        d.rounded_rectangle([px, py, px + sq, py + sq], radius=sq * 0.18, fill=color)
    for y in range(y0, y1):
        for x in range(x0, x1):
            if mono:
                if ink[y][x]:
                    cell(x, y, (255, 255, 255, 255))
                continue
            if fur[y][x]:
                d.rectangle([ox + (x - x0) * s, oy + (y - y0) * s, ox + (x - x0 + 1) * s, oy + (y - y0 + 1) * s], fill=KORA)
    if mono:
        return
    for y in range(y0, y1):
        for x in range(x0, x1):
            if ink[y][x]:
                cell(x, y, MADDER, off=s * 0.35)
    for y in range(y0, y1):
        for x in range(x0, x1):
            if ink[y][x]:
                cell(x, y, INKC)

A = ROOT / 'assets'
# adaptive icon: 108dp canvas, keep the panda inside the central 66 % safe zone
fg = Image.new('RGBA', (512, 512), (0, 0, 0, 0)); draw_panda(fg, (106, 106, 300)); fg.save(A / 'android-icon-foreground.png')
Image.new('RGBA', (512, 512), INDIGO).save(A / 'android-icon-background.png')
mono = Image.new('RGBA', (432, 432), (0, 0, 0, 0)); draw_panda(mono, (90, 90, 252), mono=True); mono.save(A / 'android-icon-monochrome.png')
icon = Image.new('RGBA', (1024, 1024), INDIGO); draw_panda(icon, (192, 192, 640)); icon.convert('RGB').save(A / 'icon.png')
fav = Image.new('RGBA', (192, 192), INDIGO); draw_panda(fav, (24, 24, 144)); fav.resize((48, 48), Image.LANCZOS).save(A / 'favicon.png')
splash = Image.new('RGBA', (1024, 1024), (0, 0, 0, 0)); draw_panda(splash, (262, 262, 500)); splash.save(A / 'splash-icon.png')
print('icons written to assets/')
