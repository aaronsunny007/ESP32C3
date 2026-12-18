#!/usr/bin/env python3
"""Draw the direct-solder physical layout sheet (docs/images/direct_solder_layout.png).

    python3 tools/make_direct_solder.py [outdir]

Shows, for the ESP32-C3 SuperMini, the 1.3" SH1106 OLED and the TTP223 touch pad:
- how a wire sits on each kind of pad in cross-section (top face or back face),
- where the joints are on each board as it sits after soldering,
- the seven joints with the face each one is soldered on.
No breadboard. Pad positions follow soldering_3_wiring.png and wiring_solid_rings.png.
Writes direct_solder_layout.html and renders it to PNG with Playwright if node is available.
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
HOLE = "#0d1117"
BOARD_ESP = "#2f6b4f"
BOARD_TOP = "#3f8a66"
SOLDER = "#aeb3bd"
SOLDER_D = "#6f747d"
WIRE = "#d7372b"
BLUE = "#1f5fb8"
GOLD = "#ffd166"


def T(x, y, s, size=16, fill=INK, weight=600, anchor="start"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}">{s}</text>')


def board_xs(x, y, w, h=26, col=BOARD_ESP):
    """Board cross-section: a slab, lighter strip on top."""
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="2" fill="{col}"/>'
            f'<rect x="{x}" y="{y}" width="{w}" height="4" fill="{BOARD_TOP}"/>')


def pad_top(cx, y_top, w=60, h=5):
    """Copper pad lying on the top face: sits just above the board top at y_top."""
    return f'<rect x="{cx - w / 2}" y="{y_top - h}" width="{w}" height="{h}" rx="1.5" fill="{COPPER}"/>'


def pad_back(cx, y_bot, w=60, h=5):
    """Copper pad on the back face: sits just under the board bottom at y_bot."""
    return f'<rect x="{cx - w / 2}" y="{y_bot}" width="{w}" height="{h}" rx="1.5" fill="{COPPER}"/>'


def hole(cx, y_top, y_bot, w=14):
    return f'<rect x="{cx - w / 2}" y="{y_top}" width="{w}" height="{y_bot - y_top}" fill="{HOLE}"/>'


def wire(d, col=WIRE, w=6):
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def cone(points):
    pts = " ".join(f"{x},{y}" for x, y in points)
    return f'<polygon points="{pts}" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'


def arrow(x1, y1, x2, y2, col=BLUE):
    import math
    a = math.atan2(y2 - y1, x2 - x1)
    L, s = 12, 0.42
    p1 = (x2 - L * math.cos(a - s), y2 - L * math.sin(a - s))
    p2 = (x2 - L * math.cos(a + s), y2 - L * math.sin(a + s))
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{col}" stroke-width="3" stroke-linecap="round"/>'
            f'<polygon points="{x2:.1f},{y2:.1f} {p1[0]:.1f},{p1[1]:.1f} {p2[0]:.1f},{p2[1]:.1f}" fill="{col}"/>')


def svg(body, w, h, label):
    return f'<svg viewBox="0 0 {w} {h}" role="img" aria-label="{label}">{body}</svg>'


# ------------------------------------------------------------ card 1: ESP, top face
esp_card = svg(
    board_xs(40, 150, 380)
    + pad_top(190, 150)
    + hole(190, 150, 176)
    + wire("M 60 143 L 200 143", WIRE, 6)
    + cone([(168, 150), (212, 150), (202, 132), (178, 132)])
    + T(40, 40, "1  the wire lies on the TOP of the pad", 16)
    + arrow(260, 60, 214, 122)
    + T(40, 232, "ESP: every wire goes on the top face,", 15, MUTED, 500)
    + T(40, 252, "beside the pin that already comes through.", 15, MUTED, 500),
    460, 265, "ESP cross-section: wire lying on the top of a pad, solder on top")

# ------------------------------------------------------------ card 2: OLED, back face
oled_card = svg(
    board_xs(40, 110, 380)
    + hole(190, 110, 136)
    + pad_back(190, 136)
    + wire("M 190 40 L 190 160 L 250 160", WIRE, 6)
    + cone([(164, 141), (216, 141), (204, 156), (178, 156)])
    + T(40, 30, "1  push the wire through the hole, from the front", 15)
    + T(40, 200, "2  bend it over under the board", 15)
    + T(40, 232, "3  solder on the BACK of the board", 15)
    + T(40, 252, "OLED: wire goes through the hole, solder on the back.", 14, MUTED, 500),
    460, 265, "OLED cross-section: wire through a hole, bent over, solder on the back")

# ------------------------------------------------------------ card 3: touch pad, check
touch_card = svg(
    # left: flat pad, top face
    board_xs(20, 150, 200, col="#8f1d1d")
    + pad_top(120, 150, 50)
    + wire("M 30 143 L 110 143", WIRE, 6)
    + cone([(100, 150), (138, 150), (130, 134), (110, 134)])
    + T(120, 200, "A: flat pad", 14, INK, 700, "middle")
    + T(120, 220, "solder on top", 14, MUTED, 600, "middle")
    # right: hole, back face
    + board_xs(240, 110, 200, col="#8f1d1d")
    + hole(340, 110, 136)
    + pad_back(340, 136, 50)
    + wire("M 340 40 L 340 160 L 380 160", WIRE, 6)
    + cone([(318, 141), (362, 141), (352, 156), (330, 156)])
    + T(340, 200, "B: holes", 14, INK, 700, "middle")
    + T(340, 220, "solder on the back", 14, MUTED, 600, "middle")
    + T(20, 40, "Check your touch pad", 16, INK, 700)
    + T(20, 252, "Which one is yours decides the face.", 14, MUTED, 500),
    460, 265, "Touch pad: flat pads are soldered on top, holes on the back")

# ------------------------------------------------------------ layout sheet
# ESP board, seen from above: rings on the top face, used pads highlighted.
PAD_X = [140 + i * 52 for i in range(8)]
TOP_Y = 110
BOT_Y = 460
ESP_USED_TOP = {3: "8", 4: "9"}           # index -> label
ESP_USED_BOT = {1: "G", 2: "3.3", 4: "3"}
layout = []
layout.append(board_xs(80, 60, 460, 440, BOARD_ESP).replace('height="26"', 'height="440"'))
for i, lab in enumerate(["5", "6", "7", "8", "9", "10", "20", "21"]):
    used = i in ESP_USED_TOP
    layout.append(f'<circle cx="{PAD_X[i]}" cy="{TOP_Y}" r="13" fill="{COPPER}" stroke="{GOLD if used else COPPER_RIM}" stroke-width="{4 if used else 2}"/>'
                  f'<circle cx="{PAD_X[i]}" cy="{TOP_Y}" r="5" fill="{HOLE}"/>')
    layout.append(T(PAD_X[i], TOP_Y - 22, lab, 15, GOLD if used else "#aeb6c2", 700 if used else 500, "middle"))
for i, lab in enumerate(["5V", "G", "3.3", "4", "3", "2", "1", "0"]):
    used = i in ESP_USED_BOT
    layout.append(f'<circle cx="{PAD_X[i]}" cy="{BOT_Y}" r="13" fill="{COPPER}" stroke="{GOLD if used else COPPER_RIM}" stroke-width="{4 if used else 2}"/>'
                  f'<circle cx="{PAD_X[i]}" cy="{BOT_Y}" r="5" fill="{HOLE}"/>')
    layout.append(T(PAD_X[i], BOT_Y + 32, lab, 15, GOLD if used else "#aeb6c2", 700 if used else 500, "middle"))
layout.append(T(120, 300, "ESP32-C3 SuperMini, top face", 17, "#ffffff", 700))
layout.append(f'<rect x="80" y="492" width="460" height="8" fill="none"/>')

# OLED board: four through-hole pads along the bottom edge, solder on the back.
OLED_X = [880, 950, 1020, 1090]
OLED_LABELS = ["VCC", "GND", "SCK", "SDA"]
layout.append(board_xs(640, 60, 560, 300, "#17408a"))
layout.append(f'<rect x="700" y="100" width="440" height="170" rx="4" fill="#0a0c10"/>')
layout.append(T(920, 190, "1.3\" OLED (SH1106)", 18, "#9fd8ff", 700, "middle"))
for x, lab in zip(OLED_X, OLED_LABELS):
    layout.append(f'<circle cx="{x}" cy="300" r="13" fill="{COPPER}" stroke="{COPPER_RIM}" stroke-width="2"/>'
                  f'<circle cx="{x}" cy="300" r="5" fill="{HOLE}"/>')
    layout.append(T(x, 332, lab, 15, "#dbe9ff", 700, "middle"))

# Touch pad: three pads, face depends on your module (see card 3).
TTP_X = [880, 950, 1020]
TTP_LABELS = ["VCC", "GND", "I/O"]
layout.append(board_xs(640, 400, 560, 140, "#8f1d1d"))
layout.append(f'<rect x="700" y="422" width="200" height="50" rx="6" fill="none" stroke="#e8a0a0" stroke-width="2" stroke-dasharray="6 5"/>')
layout.append(T(800, 452, "touch area", 15, "#ffe2e2", 700, "middle"))
for x, lab in zip(TTP_X, TTP_LABELS):
    layout.append(f'<circle cx="{x}" cy="500" r="13" fill="{COPPER}" stroke="{COPPER_RIM}" stroke-width="2"/>'
                  f'<circle cx="{x}" cy="500" r="5" fill="{HOLE}"/>')
    layout.append(T(x, 532, lab, 15, "#ffe4e4", 700, "middle"))

# face tags
def tag(x, y, s, col):
    w = 14 + len(s) * 9
    return (f'<rect x="{x}" y="{y}" width="{w}" height="26" rx="13" fill="{col}"/>'
            f'<text x="{x + w / 2}" y="{y + 18}" font-size="14" font-weight="700" fill="#ffffff" text-anchor="middle">{s}</text>')

layout.append(tag(80, 22, "ESP: solder on the TOP face", "#1b8a4b"))
layout.append(tag(640, 22, "OLED: solder on the BACK face", "#1f5fb8"))
layout.append(tag(640, 372, "TOUCH PAD: check your module (card 3)", "#b5651d"))

LAYOUT = svg("\n".join(layout), 1200, 560, "Board layout: where each joint sits after soldering")
# the layout is wider than the cards; keep its own viewBox and let it scale
LAYOUT = LAYOUT.replace('viewBox="0 0 1200 560"', 'viewBox="60 0 1160 560"')

JOINTS = [
    (1, "#d7372b", "ESP 3.3", "OLED VCC", "back"),
    (2, "#1e1e1e", "ESP G", "OLED GND", "back"),
    (3, "#1f9d55", "ESP GPIO 8", "OLED SDA", "back"),
    (4, "#e3a008", "ESP GPIO 9", "OLED SCK", "back"),
    (5, "#ff7a45", "ESP 3.3", "TTP223 VCC", "check"),
    (6, "#555c66", "ESP G", "TTP223 GND", "check"),
    (7, "#7c4dff", "ESP GPIO 3", "TTP223 I/O", "check"),
]
FACE = {"back": "back of the OLED", "check": "touch pad: see card 3"}
rows = "".join(
    f'<tr><td><span class="num" style="background:{c}">{n}</span></td><td>{a}</td><td>&rarr;</td>'
    f'<td><b>{b}</b></td><td class="face">{FACE[f]}</td></tr>'
    for n, c, a, b, f in JOINTS)

HTML = f"""<!doctype html><meta charset="utf-8">
<title>Direct solder: physical layout</title>
<style>
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 22px;max-width:1080px;line-height:1.45}}
 .lede b{{color:{INK}}}
 h2{{font-size:24px;margin:28px 0 12px;letter-spacing:-.01em}}
 .cards{{display:grid;grid-template-columns:repeat(3,1fr);gap:22px}}
 .card{{border:2px solid #dfe3ea;border-radius:12px;padding:14px 14px 12px;background:#fcfcfd}}
 .card svg{{width:100%;height:auto;display:block}}
 .card p{{font-size:15px;color:{MUTED};margin:8px 0 0;line-height:1.45}}
 .layout svg{{width:100%;height:auto;display:block;background:#fff;border-radius:10px}}
 table{{border-collapse:collapse;width:100%;font-size:17px}}
 td{{padding:8px 10px;border-bottom:1px solid #e6eaf0}}
 .num{{width:28px;height:28px;border-radius:50%;color:#fff;font-weight:700;font-size:15px;
   display:inline-grid;place-items:center}}
 .face{{color:{MUTED};font-size:15px}}
 .two{{display:grid;grid-template-columns:1fr 1fr;gap:34px;align-items:start}}
 .foot{{margin-top:26px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED};line-height:1.5}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}}
</style>
<body>
<h1>Direct solder: where each wire goes</h1>
<p class="lede"><b>Each wire is soldered straight onto its board, with no breadboard.</b> The ESP takes wires on its top face.
The OLED wire goes through its hole and is soldered on the back. The touch pad depends on its pad type, so check card 3 first.</p>

<h2>How each kind of pad is soldered</h2>
<div class="cards">
 <div class="card">{esp_card}<p>Use this for the ESP's pads.</p></div>
 <div class="card">{oled_card}<p>Use this for the screen's four pads.</p></div>
 <div class="card">{touch_card}<p>Look at your touch pad: flat copper pads or holes.</p></div>
</div>

<h2>Where the joints sit on each board</h2>
<div class="layout">{LAYOUT}</div>

<div class="two">
 <div>
  <h2>The seven joints</h2>
  <table>{rows}</table>
 </div>
 <div>
  <h2>Before you solder</h2>
  <table>
   <tr><td><b>Board flat, USB-C to the left.</b></td></tr>
   <tr><td><b>Slide the heat-shrink on</b> before the second end of each wire.</td></tr>
   <tr><td><b>Power off.</b> No USB, no battery while you solder.</td></tr>
   <tr><td><b>Wires 1 and 5</b> share ESP 3.3, <b>wires 2 and 6</b> share ESP G. Twist each pair and make one joint.</td></tr>
  </table>
 </div>
</div>
<p class="foot">Source: <code>tools/make_direct_solder.py</code>. Regenerate: <code>python3 tools/make_direct_solder.py</code>.
Pad positions match <code>docs/images/wiring_solid_rings.png</code>.</p>
</body>"""

page = OUT + "/direct_solder_layout.html"
open(page, "w").write(HTML)
print("direct_solder_layout.html written")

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
js = OUT + "/_shot_direct.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/direct_solder_layout.png"], check=True)
    print("PNG written to", OUT + "/direct_solder_layout.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
