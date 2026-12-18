#!/usr/bin/env python3
"""Draw the inside of the 1.3-inch panda case to scale (docs/images/case_fit_1_3.png).

    python3 tools/make_case_fit.py [outdir]

Numbers come from case/panda_case.scad (1.3-inch branch) and case/README.md. The file sets
the screen, touch board, ESP32, charger, switch height and buzzer. It does not place the
battery, so it is centred behind the screen; the battery and board depths follow the stack
in README steps 6 and 7. The script checks that every part sits inside the rounded outline
and lists any two parts that touch in all three directions.
"""
import math
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "images")
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

INK = "#15181d"
MUTED = "#5b6472"

# Inside of the 1.3-inch case: in_w, in_h, and the inner corner radii (r - wall)
W, H = 43.0, 50.0
RT, RB = 9 - 1.6, 4 - 1.6
DEPTH = 17.0      # rim_z: front face to the inside of the back plate
LID = 1.6         # lid_t: the back plate
MID = W / 2


def edge(v):
    """Largest distance from the middle that fits inside the rounded outline at height v."""
    if v > H - RT:
        return MID - RT + math.sqrt(max(0.0, RT * RT - (v - (H - RT)) ** 2))
    if v < RB:
        return MID - RB + math.sqrt(max(0.0, RB * RB - (RB - v) ** 2))
    return MID


# name: (u0, u1, v0, v1, z0, z1)
#   u: mm from the left inside wall, seen from the front (left = ESP32 side, right = charger and switch)
#   v: mm up from the inside bottom
#   z: mm from the front face towards the back
PARTS = {
    "glass":   (4.25, 38.75, 21.4, 44.4, 0.8, 2.0),   # 34.5 x 23.0 glass in its pocket
    "screen":  (3.8, 39.2, 15.5, 49.0, 2.8, 5.0),     # 35.4 x 33.5 board, top 1 mm below the top
    "ttp":     (14.0, 29.0, 2.0, 13.0, 1.4, 2.4),     # TTP223 15 x 11, behind the paw
    "batt":    (11.5, 31.5, 1.0, 43.0, 5.0, 11.3),    # LiPo 20 x 42 x 6.3, behind the screen
    "esp":     (0.6, 18.6, 1.0, 23.5, 11.3, 16.3),    # ESP32-C3 18 x 22.5, USB down, left
    "tp":      (25.1, 42.4, 1.0, 29.0, 11.3, 16.3),   # TP4056 17.3 x 28, USB down, right
    "rib_top": (40.0, 43.0, 14.9, 16.1, 5.6, 11.8),   # switch ribs on the right wall
    "rib_bot": (40.0, 43.0, 23.9, 25.1, 5.6, 11.8),
    "buzzer":  (0.0, 1.0, 24.5, 36.5, 2.8, 14.8),     # 12 mm disc, flat on the left wall (edge-on here)
}
LIT = (6.8, 36.2, 27.5, 42.2)   # lit pixels: 29.4 x 14.7 (dashed in the front view)


def checks():
    """Every corner inside the outline; list any two parts that touch in all three directions."""
    margins, problems = {}, []
    for name, (u0, u1, v0, v1, _z0, _z1) in PARTS.items():
        for u in (u0, u1):
            for v in (v0, v1):
                x = abs(MID - u)
                if v < 0 or v > H or x > edge(v) + 1e-9:
                    problems.append(name)
                margins[name] = min(margins.get(name, 99.0), edge(v) - x)
    assert not problems, "outside the case outline: " + ", ".join(sorted(set(problems)))
    clashes = []
    names = list(PARTS)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            A, B = PARTS[a], PARTS[b]
            ov = [min(A[k + 1], B[k + 1]) - max(A[k], B[k]) for k in (0, 2, 4)]
            if all(o > 0.05 for o in ov):
                clashes.append((a, b, round(ov[2], 2)))
    return margins, clashes


MARGINS, CLASHES = checks()
print("all parts inside the outline")
print("tightest corner (mm): " + ", ".join("%s %.2f" % (k, MARGINS[k]) for k in ("screen", "esp", "tp")))
print("depth/size overlaps: %s" % (CLASHES or "none"))


# ------------------------------------------------------------------ drawing (svg units = mm)
FX0, FYB = 10.0, 64.0   # front view: left inside wall, inside bottom
SX0 = 86.0              # side section: front face


def fx(u): return FX0 + u
def fy(v): return FYB - v
def sx(z): return SX0 + z
def sy(v): return FYB - v


def box(x0, x1, y0, y1, style):
    return '<rect x="%.2f" y="%.2f" width="%.2f" height="%.2f" %s/>' % (x0, y0, x1 - x0, y1 - y0, style)


def outline(x0, yb, w, h, rt, rb):
    """Rounded inside outline: bottom corners radius rb, top corners radius rt (all arcs sweep the same way)."""
    x1, yt = x0 + w, yb - h
    return ("M%.2f,%.2f L%.2f,%.2f A%.2f,%.2f 0 0 0 %.2f,%.2f L%.2f,%.2f A%.2f,%.2f 0 0 0 %.2f,%.2f "
            "L%.2f,%.2f A%.2f,%.2f 0 0 0 %.2f,%.2f L%.2f,%.2f A%.2f,%.2f 0 0 0 %.2f,%.2f Z") % (
        x0 + rb, yb, x1 - rb, yb, rb, rb, x1, yb - rb,
        x1, yt + rt, rt, rt, x1 - rt, yt,
        x0 + rt, yt, rt, rt, x0, yt + rt,
        x0, yb - rb, rb, rb, x0 + rb, yb)


def T(x, y, s, size=2.2, weight=600, anchor="start", fill=INK):
    return ('<text x="%.2f" y="%.2f" font-size="%.2f" font-weight="%d" fill="%s" text-anchor="%s" '
            'stroke="#ffffff" stroke-width="0.6" paint-order="stroke">%s</text>') % (x, y, size, weight, fill, anchor, s)


COL = {"glass": "#7cc7ee", "screen": "#1f5fb8", "ttp": "#e3a008", "batt": "#8a93a2",
       "esp": "#2f8f5b", "tp": "#7b5ea7", "rib_top": INK, "rib_bot": INK, "buzzer": "#3b4251"}
ALPHA = {"glass": 0.35, "screen": 0.4, "ttp": 0.9, "batt": 0.4, "esp": 0.55, "tp": 0.5,
         "rib_top": 1, "rib_bot": 1, "buzzer": 1}

# front view: everything seen through the front (the window side is removed)
front = ['<path d="%s" fill="#f4f6f9" stroke="%s" stroke-width="0.5"/>' % (outline(FX0, FYB, W, H, RT, RB), INK)]
for n in ["batt", "esp", "tp", "screen", "glass", "ttp", "buzzer", "rib_top", "rib_bot"]:
    u0, u1, v0, v1, _z0, _z1 = PARTS[n]
    front.append(box(fx(u0), fx(u1), fy(v1), fy(v0),
                     'fill="%s" fill-opacity="%s" stroke="%s" stroke-width="0.3"' % (COL[n], ALPHA[n], COL[n])))
front.append(box(fx(LIT[0]), fx(LIT[1]), fy(LIT[3]), fy(LIT[2]),
                 'fill="none" stroke="#1f5fb8" stroke-width="0.4" stroke-dasharray="1 0.8"'))
front += [
    T(fx(21.5), fy(47.0), "Screen 35.4 × 33.5", 2.0, anchor="middle"),
    T(fx(9.6), fy(16.5), "ESP32-C3", 2.0, anchor="middle"),
    T(fx(9.6), fy(14.0), "18 × 22.5", 1.8, anchor="middle"),
    T(fx(21.5), fy(8.6), "TTP223", 2.0, anchor="middle"),
    T(fx(21.5), fy(6.1), "15 × 11", 1.8, anchor="middle"),
    T(fx(33.75), fy(18.0), "TP4056", 2.0, anchor="middle"),
    T(fx(33.75), fy(15.5), "17.3 × 28", 1.8, anchor="middle"),
    T(fx(3.0), fy(30.5), "buzzer", 2.0),
    T(fx(W) + 2.0, fy(20.0), "slide switch", 2.0),
    T(FX0, 8.5, "FRONT: looking in through the window", 2.4, weight=700),
]

# side section: depth from the front face
side = [
    box(sx(0), sx(1.8), sy(H), sy(0), 'fill="#c3cad4" stroke="%s" stroke-width="0.3"' % INK),
    box(sx(DEPTH), sx(DEPTH + LID), sy(H), sy(0), 'fill="%s"' % INK),
]
for n in ["glass", "ttp", "screen", "batt", "rib_top", "rib_bot", "esp", "tp"]:
    _u0, _u1, v0, v1, z0, z1 = PARTS[n]
    side.append(box(sx(z0), sx(z1), sy(v1), sy(v0),
                    'fill="%s" fill-opacity="%s" stroke="%s" stroke-width="0.25"' % (COL[n], ALPHA[n], COL[n])))
side.append('<circle cx="%.2f" cy="%.2f" r="6" fill="%s" fill-opacity="0.85"/>' % (sx(8.8), sy(30.5), COL["buzzer"]))
side.append('<line x1="%.2f" y1="%.2f" x2="%.2f" y2="%.2f" stroke="%s" stroke-width="0.3"/>'
            % (sx(0), sy(0) + 1.6, sx(DEPTH + LID), sy(0) + 1.6, MUTED))
for z, lab in [(0.0, "front"), (5.0, "5"), (11.3, "11.3"), (DEPTH, "17 back")]:
    side.append('<line x1="%.2f" y1="%.2f" x2="%.2f" y2="%.2f" stroke="%s" stroke-width="0.3"/>'
                % (sx(z), sy(0) + 1.6, sx(z), sy(0) + 2.6, MUTED))
    side.append(T(sx(z), sy(0) + 4.6, lab, 1.8, weight=600, anchor="middle", fill=MUTED))
side.append(T(SX0, 8.5, "SIDE SECTION: depth from the front", 2.4, weight=700))

# callouts: (text, point z, point v, label v)
LEAD_X = sx(DEPTH + LID) + 4
CALL = [
    ("Screen board 35.4 × 33.5", 3.9, 40.0, 46.0),
    ("Glass in its pocket", 1.4, 34.0, 37.0),
    ("TTP223 touch board", 1.9, 7.5, 13.0),
    ("LiPo 20 × 42 × 6.3", 8.1, 24.0, 26.0),
    ("Buzzer Ø12, left wall", 8.8, 30.5, 32.0),
    ("Switch ribs, switch between", 6.0, 16.0, 19.0),
    ("ESP32-C3 and TP4056, back", 13.8, 9.0, 6.0),
    ("Back plate 1.6 mm", 17.8, 50.0, 50.0),
]
for text, z, v, vl in CALL:
    side.append('<line x1="%.2f" y1="%.2f" x2="%.2f" y2="%.2f" stroke="%s" stroke-width="0.25"/>'
                % (sx(z), sy(v), LEAD_X, sy(vl), MUTED))
    side.append(T(LEAD_X + 0.8, sy(vl) + 0.7, text, 2.0))

legend = [
    T(10, 74.5, "Drawn to scale, 1 mm = 1 mm. Inside 43 × 50 mm, 17 mm deep (README stack: screen 5, battery 6.3, boards 5, spare 0.7).", 1.9, weight=500, fill=MUTED),
    T(10, 78.5, "The file places the screen, touch board, ESP32, charger, switch height and buzzer. The battery is centred behind the screen.", 1.9, weight=500, fill=MUTED),
    T(10, 82.5, "Dashed outline = lit pixels. Battery and board depths follow the README, so test-fit before you glue.", 1.9, weight=500, fill=MUTED),
]

SVG = ('<svg viewBox="0 0 150 86" role="img" aria-label="Inside of the 1.3-inch panda case, front view and side section, to scale">'
       + "\n".join(front + side + legend) + "</svg>")

ROWS = [
    ("Screen board (SH1106)", "35.4 × 33.5", "top, centred", "2.8–5.0"),
    ("Screen glass", "34.5 × 23.0", "in the window pocket", "0.8–2.0"),
    ("Touch board TTP223", "15 × 11", "bottom centre, behind the paw", "1.4–2.4, flat on the front wall"),
    ("LiPo 602040", "20 × 42 × 6.3", "centred, behind the screen", "5.0–11.3"),
    ("ESP32-C3 SuperMini", "18 × 22.5", "bottom left, USB down", "11.3–16.3, on the back plate"),
    ("TP4056 charger", "17.3 × 28", "bottom right, USB down", "11.3–16.3, on the back plate"),
    ("Slide switch", "measure it", "right wall, between the two ribs; lever through the slot", "about 7–10 (lever slot 7.3–9.7)"),
    ("Buzzer, passive 12 mm disc", "Ø 12", "left wall, centre 30.5 up", "2.8–14.8 (centre 8.8)"),
]
table = "".join("<tr><td><b>%s</b></td><td>%s</td><td>%s</td><td>%s</td></tr>" % r for r in ROWS)

m_scr = MARGINS["screen"]
m_boards = min(MARGINS["esp"], MARGINS["tp"])
clash_depth = max((z for _a, _b, z in CLASHES), default=0.0)
if clash_depth:
    charger_li = ("<li>Charger board and switch ribs: they overlap <b>%.1f mm</b> in depth at the right wall (ribs reach 11.8 mm, "
                  "the boards start at 11.3 mm). Shift the boards 0.5 mm towards the back, into the 0.7 mm spare, "
                  "or trim the charger's top-right corner.</li>") % clash_depth
else:
    charger_li = "<li>Charger board and switch ribs: no overlap in depth.</li>"
checks_html = (
    "<li>Screen board top corners sit <b>%.1f mm</b> inside the rounded case corner. Test-fit it first; this is the tightest spot.</li>"
    + charger_li
    + "<li>Switch: the ribs leave <b>7.8 mm</b> between them. Measure the switch across that gap.</li>"
    "<li>Battery: must be 6.3 mm thick or less and about 42 mm long.</li>"
    "<li>ESP32 and charger bottom corners sit <b>%.2f mm</b> inside the wall. Check both boards sit square against the stops.</li>"
) % (m_scr, m_boards)

HTML = """<!doctype html><meta charset="utf-8">
<title>Panda case: parts to scale</title>
<style>
 *{box-sizing:border-box}
 body{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;font-family:'IBM Plex Sans',system-ui,sans-serif;color:#15181d}
 h1{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}
 .lede{font-size:18px;color:#5b6472;margin:0 0 20px;max-width:1100px;line-height:1.45}
 .pic svg{width:100%;height:auto;display:block;background:#fff;border:2px solid #dfe3ea;border-radius:12px}
 .grid{display:grid;grid-template-columns:1fr 1fr;gap:34px;align-items:start;margin-top:24px}
 h2{font-size:22px;margin:0 0 10px;letter-spacing:-.01em}
 table{border-collapse:collapse;width:100%;font-size:15.5px}
 td{padding:7px 8px;border-bottom:1px solid #e6eaf0;vertical-align:top}
 .warn{border-left:5px solid #d7372b;background:#fdf4f3;padding:12px 16px 12px 30px;margin-top:22px;font-size:15.5px;line-height:1.5;border-radius:6px}
 .warn li{margin:4px 0}
 .foot{margin-top:24px;padding-top:14px;border-top:2px solid #15181d;font-size:14px;color:#5b6472;line-height:1.5}
 code{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}
</style>
<body>
<h1>Panda case: parts to scale</h1>
<p class="lede"><b>The inside of the 1.3-inch case, 43 × 50 mm and 17 mm deep, with every part at its real size.</b>
Use it to plan the layout and to test-fit the boards before you glue anything.</p>
<div class="pic">""" + SVG + """</div>
<div class="grid">
 <div>
  <h2>What goes where</h2>
  <table>""" + table + """</table>
 </div>
 <div>
  <h2>Check before you glue</h2>
  <ul class="warn" style="list-style:disc;margin-top:0">""" + checks_html + """</ul>
 </div>
</div>
<p class="foot">Source: <code>tools/make_case_fit.py</code>, numbers from <code>case/panda_case.scad</code> and <code>case/README.md</code>. Regenerate: <code>python3 tools/make_case_fit.py</code>.</p>
</body>"""

page = os.path.join(OUT, "case_fit_1_3.html")
with open(page, "w", encoding="utf-8") as fh:
    fh.write(HTML)
print("case_fit_1_3.html written")

SHOT = """const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch();
  const [src, out] = process.argv.slice(2);
  const p = await b.newPage({ viewport: { width: 1500, height: 1200 }, deviceScaleFactor: 2 });
  await p.goto('file://' + src);
  await p.waitForTimeout(600);
  await p.screenshot({ path: out, fullPage: true });
  await b.close();
})();"""
js = os.path.join(OUT, "_shot_case.js")
with open(js, "w") as fh:
    fh.write(SHOT)
try:
    subprocess.run(["node", js, page, os.path.join(OUT, "case_fit_1_3.png")], check=True)
    print("PNG written to", os.path.join(OUT, "case_fit_1_3.png"))
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
