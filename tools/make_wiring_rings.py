#!/usr/bin/env python3
"""Draw the direct-solder wiring sheet (docs/images/wiring_solid_rings.png).

    python3 tools/make_wiring_rings.py [outdir]

Each of the seven wires is soldered straight from a solid copper ring pad on the
ESP32-C3 SuperMini to a solid copper ring pad on the 1.3" SH1106 OLED or the
TTP223 touch pad. No breadboard anywhere.

Pins come from firmware/bag_clip/config.h:
    SDA 8 - SCK 9 - touch 3 - power 3.3 and G
Writes wiring_solid_rings.html and renders it to PNG with Playwright if node is available.
"""
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../docs/images"
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

INK = "#15181d"
MUTED = "#5b6472"
COPPER = "#c8862a"
COPPER_RIM = "#8a5a16"
HOLE = "#15181d"
BOARD = "#2f6b4f"
BOARD_TOP = "#3f8a66"

# ------------------------------------------------------------------ geometry
# ESP32-C3 SuperMini, USB-C socket pointing left. Ring pads on the top and bottom rows.
ESP = dict(x=150, y=350, w=430, h=200)
TOP_LABELS = ["5", "6", "7", "8", "9", "10", "20", "21"]
BOT_LABELS = ["5V", "G", "3.3", "4", "3", "2", "1", "0"]
PX = [186 + i * 52 for i in range(8)]
TOP_Y = 378
BOT_Y = 522

# Module pads all sit on one x column, so each wire ends on a ring at RING_X.
RING_X = 1140
RING_R = 12
HOLE_R = 5

# 1.3" SH1106 OLED: pad order printed on this board is VCC, GND, SCK, SDA.
OLED = dict(x=1180, y=120, w=420, h=280)
OLED_PADS = [("VCC", 170), ("GND", 205), ("SCK", 240), ("SDA", 275)]

# TTP223 touch pad: pads A and B are not soldered.
TTP = dict(x=1180, y=620, w=300, h=220)
TTP_PADS = [("VCC", 670), ("GND", 705), ("I/O", 740)]

# (wire no., colour, ESP pad, module pad, path from the ESP ring to the module ring)
W = [
    (1, "#d7372b", "3.3",     "OLED VCC",
     f"M {PX[2]} {BOT_Y} V 580 H 1000 V 170 H {RING_X}"),
    (2, "#1e1e1e", "G",       "OLED GND",
     f"M {PX[1]} {BOT_Y} V 600 H 1020 V 205 H {RING_X}"),
    (3, "#1f9d55", "GPIO 8",  "OLED SDA",
     f"M {PX[3]} {TOP_Y} V 120 H 1060 V 275 H {RING_X}"),
    (4, "#e3a008", "GPIO 9",  "OLED SCK",
     f"M {PX[4]} {TOP_Y} V 150 H 1040 V 240 H {RING_X}"),
    (5, "#ff7a45", "3.3",     "TTP223 VCC",
     f"M {PX[2]} {BOT_Y} L 306 562 V 930 H 1100 V 670 H {RING_X}"),
    (6, "#555c66", "G",       "TTP223 GND",
     f"M {PX[1]} {BOT_Y} L 222 562 V 950 H 1080 V 705 H {RING_X}"),
    (7, "#7c4dff", "GPIO 3",  "TTP223 I/O",
     f"M {PX[4]} {BOT_Y} L 410 562 V 970 H 1060 V 740 H {RING_X}"),
]

# number bubbles: at the module end and at the ESP end
MOD_BUB = {1: (1080, 170), 2: (1080, 205), 3: (1080, 275), 4: (1080, 240),
           5: (1080, 670), 6: (1080, 705), 7: (1080, 740)}
ESP_BUB = {1: (PX[2] + 2, 578), 2: (PX[1] - 26, 598), 3: (PX[3], 146), 4: (PX[4] + 26, 176),
           5: (330, 598), 6: (222, 628), 7: (436, 606)}


# ------------------------------------------------------------------ pieces
def T(x, y, s, size=17, fill=INK, weight=600, anchor="start", halo=True):
    """Label. On white it gets a white halo so wires never wash it out; on the dark boards it has none."""
    extra = ' stroke="#fff" stroke-width="5" paint-order="stroke"' if halo else ''
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}"{extra}>{s}</text>')


def ring(cx, cy, r=RING_R, hole=HOLE_R):
    """Solid copper ring pad with its hole."""
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{COPPER}" stroke="{COPPER_RIM}" stroke-width="2"/>'
            f'<circle cx="{cx}" cy="{cy}" r="{hole}" fill="{HOLE}"/>')


def open_pad(cx, cy, r=8):
    """Pad left unsoldered (touch pad A and B)."""
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="#e8a0a0" stroke-width="2" '
            f'stroke-dasharray="4 3"/>')


def wire_path(d, col, w=6.5):
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def bubble(x, y, n, col, fill):
    txt = "#fff" if fill == col else col
    return (f'<circle cx="{x}" cy="{y}" r="15" fill="{fill}" stroke="{col}" stroke-width="3"/>'
            f'<text x="{x}" y="{y + 6}" font-size="17" font-weight="700" fill="{txt}" '
            f'text-anchor="middle">{n}</text>')


# ------------------------------------------------------------------ svg body
parts = [f'<svg viewBox="0 0 1760 1000" role="img" aria-label="Wiring diagram: seven wires soldered straight '
         f'from solid ring pads on the ESP32-C3 to the OLED and the touch pad, no breadboard.">']

# ESP board
e = ESP
parts.append(f'<rect x="{e["x"]}" y="{e["y"]}" width="{e["w"]}" height="{e["h"]}" rx="10" '
             f'fill="#1b2029" stroke="#0d1117" stroke-width="2"/>')
parts.append(f'<rect x="{e["x"] - 34}" y="{e["y"] + 68}" width="40" height="64" rx="8" fill="#9aa2ad"/>'
             f'<rect x="{e["x"] - 26}" y="{e["y"] + 80}" width="24" height="40" rx="6" fill="#4a515b"/>'
             f'<text x="{e["x"] - 22}" y="{e["y"] + 156}" font-size="17" fill="{MUTED}" '
             f'text-anchor="middle" font-weight="600">USB-C</text>')
parts.append(f'<rect x="{e["x"] + 120}" y="{e["y"] + 60}" width="120" height="80" rx="6" fill="#cfd5dd"/>'
             f'<text x="{e["x"] + 180}" y="{e["y"] + 106}" font-size="16" fill="#3a414b" '
             f'text-anchor="middle" font-weight="700">ESP32-C3</text>')
parts.append(f'<text x="{e["x"]}" y="{e["y"] - 22}" font-size="24" font-weight="700" fill="{INK}" '
             f'stroke="#fff" stroke-width="7" paint-order="stroke">ESP32-C3</text>')

# wires go under the rings
for n, col, frm, to, d in W:
    parts.append(wire_path(d, "#ffffff", 12) + wire_path(d, col))

for i, lab in enumerate(TOP_LABELS):
    hot = lab in ("8", "9")
    parts.append(ring(PX[i], TOP_Y, 13, 5))
    parts.append(T(PX[i], TOP_Y + 30, lab, 18, "#ffd166" if hot else "#aeb6c2",
                   "700" if hot else "500", "middle", halo=False))
for i, lab in enumerate(BOT_LABELS):
    hot = lab in ("3.3", "G", "3")
    parts.append(ring(PX[i], BOT_Y, 13, 5))
    parts.append(T(PX[i], BOT_Y - 24, lab, 18, "#ffd166" if hot else "#aeb6c2",
                   "700" if hot else "500", "middle", halo=False))

# OLED board
o = OLED
parts.append(f'<rect x="{o["x"]}" y="{o["y"]}" width="{o["w"]}" height="{o["h"]}" rx="10" '
             f'fill="#17408a" stroke="#0e2a5c" stroke-width="2"/>')
parts.append(f'<rect x="{o["x"] + 60}" y="{o["y"] + 48}" width="{o["w"] - 110}" height="{o["h"] - 116}" '
             f'rx="4" fill="#0a0c10"/>')
parts.append(f'<text x="{o["x"] + 60 + (o["w"] - 110) / 2}" y="{o["y"] + 150}" font-size="26" '
             f'fill="#9fd8ff" text-anchor="middle" font-family="monospace">128 x 64</text>')
parts.append(T(o["x"], o["y"] - 22, "1.3&quot; OLED (SH1106)", 24, INK, 700))
for lab, y in OLED_PADS:
    parts.append(ring(RING_X, y))
    parts.append(T(o["x"] + 22, y + 6, lab, 19, "#dbe9ff", 700, halo=False))

# TTP223 board
t = TTP
parts.append(f'<rect x="{t["x"]}" y="{t["y"]}" width="{t["w"]}" height="{t["h"]}" rx="10" '
             f'fill="#8f1d1d" stroke="#5e1010" stroke-width="2"/>')
parts.append(f'<rect x="{t["x"] + 80}" y="{t["y"] + 42}" width="150" height="110" rx="8" fill="#b13030" '
             f'stroke="#e8a0a0" stroke-width="2" stroke-dasharray="6 5"/>')
parts.append(T(t["x"] + 155, t["y"] + 104, "touch area", 18, "#ffe2e2", 700, "middle", halo=False))
parts.append(open_pad(t["x"] + 40, t["y"] + 184) + open_pad(t["x"] + 70, t["y"] + 184))
parts.append(T(t["x"] + 24, t["y"] + 210, "A, B: leave open", 14, "#ffd9d9", 600, "start", halo=False))
parts.append(T(t["x"], t["y"] - 22, "TTP223 touch pad", 24, INK, 700))
for lab, y in TTP_PADS:
    parts.append(ring(RING_X, y))
    parts.append(T(t["x"] + 22, y + 6, lab, 19, "#ffe4e4", 700, halo=False))

# number bubbles, drawn last so they sit on top of everything
for n, col, frm, to, d in W:
    mx, my = MOD_BUB[n]
    parts.append(bubble(mx, my, n, col, col))
    ex, ey = ESP_BUB[n]
    parts.append(bubble(ex, ey, n, col, "#ffffff"))

parts.append('</svg>')
SVG = "\n".join(parts)

# ------------------------------------------------------------------ text
JOINTS = [
    (1, "#d7372b", "ESP 3.3", "OLED VCC"),
    (2, "#1e1e1e", "ESP G", "OLED GND"),
    (3, "#1f9d55", "ESP GPIO 8", "OLED SDA"),
    (4, "#e3a008", "ESP GPIO 9", "OLED SCK"),
    (5, "#ff7a45", "ESP 3.3", "TTP223 VCC"),
    (6, "#555c66", "ESP G", "TTP223 GND"),
    (7, "#7c4dff", "ESP GPIO 3", "TTP223 I/O"),
]
rows = "".join(
    f'<tr><td><span class="num" style="background:{c}">{n}</span></td><td>{a}</td>'
    f'<td>&rarr;</td><td><b>{b}</b></td></tr>'
    for n, c, a, b in JOINTS)

NOTES = [
    ("Two wires share each power pad.", "Wires 1 and 5 both go on ESP <b>3.3</b>, wires 2 and 6 both on ESP <b>G</b>. "
     "Twist the two ends together and make one joint on that ring."),
    ("Use 3.3 and G, not 5V.", "5V is the battery feed through the diode, added in a later step."),
    ("Touch pad A and B stay bare.", "A solder blob there switches the sensor to toggle mode."),
    ("Screen type.", "Build with <code>OLED_TYPE OLED_SH1106</code> in <code>firmware/bag_clip/config.h</code>."),
]
notes = "".join(f'<li><b class="h">{h}</b>{t}</li>' for h, t in NOTES)

HTML = f"""<!doctype html><meta charset="utf-8">
<title>Wiring: solid ring pads</title>
<style>
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 22px;max-width:1080px;line-height:1.45}}
 .lede b{{color:{INK}}}
 svg{{width:100%;height:auto;display:block;margin:0 0 10px}}
 .grid{{display:grid;grid-template-columns:1fr 1fr;gap:34px;align-items:start}}
 h2{{font-size:24px;margin:26px 0 12px;letter-spacing:-.01em}}
 table{{border-collapse:collapse;width:100%;font-size:18px}}
 td{{padding:8px 10px;border-bottom:1px solid #e6eaf0}}
 .num{{width:30px;height:30px;border-radius:50%;color:#fff;font-weight:700;font-size:16px;
   display:inline-grid;place-items:center}}
 ul{{list-style:none;margin:0;padding:0}}
 li{{font-size:17px;line-height:1.45;padding:10px 0;border-bottom:1px solid #eceff4}}
 li b.h{{display:block;font-size:17.5px;margin-bottom:2px}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}}
 .foot{{margin-top:26px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED};line-height:1.5}}
</style>
<body>
<h1>Wiring: solid ring pads, no breadboard</h1>
<p class="lede"><b>Seven wires, each soldered straight from a ring pad on the ESP32-C3 to a ring pad on the screen or the touch pad.</b>
Every ring is a solid copper pad with a hole. Power comes from 3.3 and G, data from GPIO 8 and 9, touch from GPIO 3.</p>
{SVG}
<div class="grid">
 <div>
  <h2>The seven joints</h2>
  <table>{rows}</table>
 </div>
 <div>
  <h2>Before you solder</h2>
  <ul>{notes}</ul>
 </div>
</div>
<p class="foot">Pins from <code>firmware/bag_clip/config.h</code>: SDA 8 &middot; SCK 9 &middot; touch 3.
Regenerate: <code>python3 tools/make_wiring_rings.py</code></p>
</body>"""

page = OUT + "/wiring_solid_rings.html"
open(page, "w").write(HTML)
print("wiring_solid_rings.html written")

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
js = OUT + "/_shot_rings.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/wiring_solid_rings.png"], check=True)
    print("PNG written to", OUT + "/wiring_solid_rings.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
