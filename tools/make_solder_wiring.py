#!/usr/bin/env python3
"""Draw the soldered-wiring reference sheet (docs/images/soldering_3_wiring.png).

    python3 tools/make_solder_wiring.py [outdir]

Top-down picture of the three boards that get wired together - ESP32-C3
SuperMini, 1.3" SH1106 OLED, TTP223 touch pad - with the seven wires, the pads
they land on, and the joint-by-joint checklist underneath.

Pins come from firmware/bag_clip/config.h:
    SDA 8 - SCL/SCK 9 - touch 3 - battery 4 - buzzer 10
Writes page3.html and renders it to PNG with Playwright if node is available.
"""
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../docs/images"
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

# ------------------------------------------------------------------ geometry
# ESP32-C3 SuperMini, USB-C socket pointing left.
ESP = dict(x=150, y=350, w=430, h=200)
TOP_LABELS = ["5", "6", "7", "8", "9", "10", "20", "21"]
BOT_LABELS = ["5V", "G", "3.3", "4", "3", "2", "1", "0"]
PX = [186 + i * 52 for i in range(8)]       # pad centres, left to right
TOP_Y = 378
BOT_Y = 522

# 1.3" SH1106 OLED. Pad order printed on this board: VCC, GND, SCK, SDA.
OLED = dict(x=1150, y=120, w=450, h=280)
OLED_PADS = [("VCC", 170), ("GND", 205), ("SCK", 240), ("SDA", 275)]

# TTP223 touch pad, pads A and B left open.
TTP = dict(x=1150, y=620, w=300, h=220)
TTP_PADS = [("VCC", 670), ("GND", 705), ("I/O", 740)]

PAD_X = 1120        # where a wire meets the module pad

INK = "#15181d"
MUTED = "#5b6472"

# wire: number, colour, from-pad, to-pad, path
W = [
    (1, "#d7372b", "ESP 3.3",    "OLED VCC",
     f"M {PX[2]} {BOT_Y} V 580 H 1000 V 170 H {PAD_X}"),
    (2, "#1e1e1e", "ESP G",      "OLED GND",
     f"M {PX[1]} {BOT_Y} V 600 H 1020 V 205 H {PAD_X}"),
    (3, "#1f9d55", "ESP GPIO 8", "OLED SDA",
     f"M {PX[3]} {TOP_Y} V 120 H 1060 V 275 H {PAD_X}"),
    (4, "#e3a008", "ESP GPIO 9", "OLED SCK",
     f"M {PX[4]} {TOP_Y} V 150 H 1040 V 240 H {PAD_X}"),
    (5, "#ff7a45", "ESP 3.3",    "TTP223 VCC",
     f"M {PX[2]} {BOT_Y} L 306 562 V 930 H 1100 V 670 H {PAD_X}"),
    (6, "#555c66", "ESP G",      "TTP223 GND",
     f"M {PX[1]} {BOT_Y} L 222 562 V 950 H 1080 V 705 H {PAD_X}"),
    (7, "#7c4dff", "ESP GPIO 3", "TTP223 I/O",
     f"M {PX[4]} {BOT_Y} L 410 562 V 970 H 1060 V 740 H {PAD_X}"),
]


def round_path(d, r=14):
    """Turn an orthogonal M/H/V/L path into one with rounded corners."""
    pts, cur = [], [0.0, 0.0]
    for tok in d.replace(",", " ").split():
        if tok in "MHVL":
            op = tok
            buf = []
        else:
            buf.append(float(tok))
            if op == "M" and len(buf) == 2:
                cur = [buf[0], buf[1]]
                pts.append(tuple(cur))
                buf = []
            elif op == "L" and len(buf) == 2:
                cur = [buf[0], buf[1]]
                pts.append(tuple(cur))
                buf = []
            elif op == "H":
                cur = [buf[0], cur[1]]
                pts.append(tuple(cur))
                buf = []
            elif op == "V":
                cur = [cur[0], buf[0]]
                pts.append(tuple(cur))
                buf = []
    out = [f"M {pts[0][0]} {pts[0][1]}"]
    for i in range(1, len(pts) - 1):
        a, b, c = pts[i - 1], pts[i], pts[i + 1]
        r1 = min(r, abs(b[0] - a[0]) / 2 or r, abs(b[1] - a[1]) / 2 or r)
        r2 = min(r, abs(c[0] - b[0]) / 2 or r, abs(c[1] - b[1]) / 2 or r)
        rr = max(2.0, min(r1, r2))
        ux, uy = _unit(b, a)
        vx, vy = _unit(b, c)
        out.append(f"L {b[0] + ux * rr} {b[1] + uy * rr}")
        out.append(f"Q {b[0]} {b[1]} {b[0] + vx * rr} {b[1] + vy * rr}")
    out.append(f"L {pts[-1][0]} {pts[-1][1]}")
    return " ".join(out)


def _unit(frm, to):
    dx, dy = to[0] - frm[0], to[1] - frm[1]
    n = (dx * dx + dy * dy) ** 0.5 or 1.0
    return dx / n, dy / n


# ------------------------------------------------------------------ svg body
svg = [f'<svg viewBox="0 0 1760 1070" role="img" aria-label="Top-down soldering '
       'diagram: ESP32-C3 SuperMini with USB-C to the left, the 1.3 inch OLED top '
       'right and the TTP223 touch pad bottom right, joined by seven numbered wires.">']

svg.append('''<defs>
<linearGradient id="pcbEsp" x1="0" y1="0" x2="0" y2="1">
  <stop offset="0" stop-color="#2b3340"/><stop offset="1" stop-color="#1b2husk"/></linearGradient>
</defs>'''.replace("1b2husk", "1b2029"))

# ---- ESP32-C3 SuperMini
e = ESP
svg.append(f'<rect x="{e["x"]}" y="{e["y"]}" width="{e["w"]}" height="{e["h"]}" rx="10" '
           f'fill="url(#pcbEsp)" stroke="#0d1117" stroke-width="2"/>')
# USB-C socket on the left edge
svg.append(f'<rect x="{e["x"]-34}" y="{e["y"]+68}" width="40" height="64" rx="8" fill="#9aa2ad"/>'
           f'<rect x="{e["x"]-26}" y="{e["y"]+80}" width="24" height="40" rx="6" fill="#4a515b"/>'
           f'<text x="{e["x"]-14}" y="{e["y"]+156}" font-size="17" fill="{MUTED}" '
           f'text-anchor="middle" font-weight="600">USB-C</text>')
# shield / chip blocks so it reads as the real board
svg.append(f'<rect x="{e["x"]+120}" y="{e["y"]+60}" width="120" height="80" rx="6" fill="#cfd5dd"/>'
           f'<text x="{e["x"]+180}" y="{e["y"]+106}" font-size="16" fill="#3a414b" '
           f'text-anchor="middle" font-weight="700">ESP32-C3</text>')
svg.append(f'<rect x="{e["x"]+265}" y="{e["y"]+74}" width="52" height="52" rx="4" fill="#3c4553"/>')
svg.append(f'<circle cx="{e["x"]+350}" cy="{e["y"]+100}" r="9" fill="#2f6fd0"/>'
           f'<text x="{e["x"]+350}" y="{e["y"]+128}" font-size="13" fill="#8d96a3" '
           f'text-anchor="middle">LED</text>')

# ESP pads + labels
for i, lab in enumerate(TOP_LABELS):
    hot = lab in ("8", "9")
    svg.append(f'<circle cx="{PX[i]}" cy="{TOP_Y}" r="13" fill="#c8862a" stroke="#8a5a16" stroke-width="2"/>'
               f'<circle cx="{PX[i]}" cy="{TOP_Y}" r="5" fill="#15181d"/>')
    svg.append(f'<text x="{PX[i]}" y="{TOP_Y+30}" font-size="18" text-anchor="middle" '
               f'font-weight="{"700" if hot else "500"}" fill="{"#ffd166" if hot else "#aeb6c2"}">{lab}</text>')
for i, lab in enumerate(BOT_LABELS):
    hot = lab in ("3.3", "G", "3")
    svg.append(f'<circle cx="{PX[i]}" cy="{BOT_Y}" r="13" fill="#c8862a" stroke="#8a5a16" stroke-width="2"/>'
               f'<circle cx="{PX[i]}" cy="{BOT_Y}" r="5" fill="#15181d"/>')
    svg.append(f'<text x="{PX[i]}" y="{BOT_Y-24}" font-size="18" text-anchor="middle" '
               f'font-weight="{"700" if hot else "500"}" fill="{"#ffd166" if hot else "#aeb6c2"}">{lab}</text>')


# ---- OLED
o = OLED
svg.append(f'<rect x="{o["x"]}" y="{o["y"]}" width="{o["w"]}" height="{o["h"]}" rx="10" '
           f'fill="#17408a" stroke="#0e2a5c" stroke-width="2"/>')
svg.append(f'<rect x="{o["x"]+58}" y="{o["y"]+48}" width="{o["w"]-96}" height="{o["h"]-116}" rx="4" fill="#0a0c10"/>')
svg.append(f'<text x="{o["x"]+o["w"]/2+30}" y="{o["y"]+150}" font-size="26" fill="#9fd8ff" '
           f'text-anchor="middle" font-family="monospace">128 x 64</text>')
svg.append(f'<text x="{o["x"]}" y="{o["y"]-22}" font-size="24" font-weight="700" fill="{INK}">'
           '1.3&quot; OLED (SH1106)</text>')
svg.append(f'<text x="{o["x"]}" y="{o["y"]+o["h"]+32}" font-size="16" fill="{MUTED}">'
           'pad order on this board: VCC, GND, SCK, SDA &mdash; read the silkscreen, not this picture</text>')
for lab, y in OLED_PADS:
    svg.append(f'<rect x="{o["x"]-4}" y="{y-13}" width="34" height="26" rx="4" fill="#c8862a" '
               f'stroke="#8a5a16" stroke-width="2"/>'
               f'<circle cx="{o["x"]+13}" cy="{y}" r="5" fill="#0e2a5c"/>')
    svg.append(f'<text x="{o["x"]+44}" y="{y+6}" font-size="19" font-weight="700" fill="#dbe9ff">{lab}</text>')

# ---- TTP223
t = TTP
svg.append(f'<rect x="{t["x"]}" y="{t["y"]}" width="{t["w"]}" height="{t["h"]}" rx="10" '
           f'fill="#8f1d1d" stroke="#5e1010" stroke-width="2"/>')
svg.append(f'<rect x="{t["x"]+96}" y="{t["y"]+42}" width="150" height="110" rx="8" fill="#b13030" '
           f'stroke="#e8a0a0" stroke-width="2" stroke-dasharray="6 5"/>')
svg.append(f'<text x="{t["x"]+171}" y="{t["y"]+104}" font-size="18" fill="#ffe2e2" '
           f'text-anchor="middle" font-weight="700">touch area</text>')
svg.append(f'<rect x="{t["x"]+96}" y="{t["y"]+170}" width="26" height="14" rx="3" fill="#d9a2a2"/>'
           f'<rect x="{t["x"]+136}" y="{t["y"]+170}" width="26" height="14" rx="3" fill="#d9a2a2"/>'
           f'<text x="{t["x"]+96}" y="{t["y"]+206}" font-size="15" fill="#ffd9d9" font-weight="600">'
           'pads A and B: leave open</text>')
svg.append(f'<text x="{t["x"]}" y="{t["y"]-22}" font-size="24" font-weight="700" fill="{INK}">'
           'TTP223 touch pad</text>')
svg.append(f'<text x="{t["x"]}" y="{t["y"]+t["h"]+32}" font-size="16" fill="{MUTED}">'
           'no solder on A or B &mdash; a blob there flips it to toggle mode</text>')
for lab, y in TTP_PADS:
    svg.append(f'<rect x="{t["x"]-4}" y="{y-13}" width="34" height="26" rx="4" fill="#c8862a" '
               f'stroke="#8a5a16" stroke-width="2"/>'
               f'<circle cx="{t["x"]+13}" cy="{y}" r="5" fill="#5e1010"/>')
    svg.append(f'<text x="{t["x"]+44}" y="{y+6}" font-size="19" font-weight="700" fill="#ffe4e4">{lab}</text>')

# ---- wires
for n, col, frm, to, d in W:
    p = round_path(d)
    svg.append(f'<path d="{p}" fill="none" stroke="#ffffff" stroke-width="12" '
               f'stroke-linecap="round" stroke-linejoin="round" opacity="0.9"/>')
    svg.append(f'<path d="{p}" fill="none" stroke="{col}" stroke-width="6.5" '
               f'stroke-linecap="round" stroke-linejoin="round"/>')
# numbered bubbles at the module end
BUB = {1: (1068, 170), 2: (1068, 205), 3: (1068, 275), 4: (1068, 240),
       5: (1068, 670), 6: (1068, 705), 7: (1068, 740)}
for n, col, frm, to, d in W:
    bx, by = BUB[n]
    svg.append(f'<circle cx="{bx}" cy="{by}" r="16" fill="{col}" stroke="#fff" stroke-width="3"/>'
               f'<text x="{bx}" y="{by+7}" font-size="18" font-weight="700" fill="#fff" '
               f'text-anchor="middle">{n}</text>')
# and at the ESP end
ESPBUB = {1: (PX[2] + 2, 578), 2: (PX[1] - 26, 598), 3: (PX[3], 146), 4: (PX[4] + 26, 176),
          5: (330, 598), 6: (222, 628), 7: (436, 606)}
for n, col, frm, to, d in W:
    bx, by = ESPBUB[n]
    svg.append(f'<circle cx="{bx}" cy="{by}" r="15" fill="#fff" stroke="{col}" stroke-width="4"/>'
               f'<text x="{bx}" y="{by+6}" font-size="17" font-weight="700" fill="{col}" '
               f'text-anchor="middle">{n}</text>')

# ---- callout: two wires share the 3.3 pad, two share G
svg.append(f'<g><rect x="560" y="672" width="430" height="152" rx="12" fill="#fff8e6" '
           f'stroke="#e0b24c" stroke-width="2"/>'
           f'<text x="584" y="708" font-size="19" font-weight="700" fill="#7a5410">'
           'Two wires on one pad</text>'
           f'<text x="584" y="738" font-size="16" fill="#5b4a22">Wires 1 and 5 both sit on <tspan '
           f'font-weight="700">3.3</tspan>, wires 2 and 6 both on <tspan font-weight="700">G</tspan>.</text>'
           f'<text x="584" y="764" font-size="16" fill="#5b4a22">Twist the two stripped ends together, '
           'tin them as one,</text>'
           f'<text x="584" y="790" font-size="16" fill="#5b4a22">then make a single joint. Easier than '
           'stacking two.</text></g>')

svg.append(f'<text x="{e["x"]}" y="{e["y"]-22}" font-size="24" font-weight="700" fill="{INK}" '
           f'stroke="#fff" stroke-width="7" paint-order="stroke">ESP32-C3 SuperMini</text>')

svg.append('</svg>')
SVG = "\n".join(svg)

# ------------------------------------------------------------------ joint list
JOINTS = [
    (1, "#d7372b", "ESP <b>3.3</b>", "OLED <b>VCC</b>", "red"),
    (2, "#1e1e1e", "ESP <b>G</b>", "OLED <b>GND</b>", "black"),
    (3, "#1f9d55", "ESP <b>GPIO 8</b>", "OLED <b>SDA</b>", "green &middot; data"),
    (4, "#e3a008", "ESP <b>GPIO 9</b>", "OLED <b>SCK</b>", "yellow &middot; clock"),
    (5, "#ff7a45", "ESP <b>3.3</b>", "TTP223 <b>VCC</b>", "orange"),
    (6, "#555c66", "ESP <b>G</b>", "TTP223 <b>GND</b>", "grey"),
    (7, "#7c4dff", "ESP <b>GPIO 3</b>", "TTP223 <b>I/O</b>", "violet &middot; wakes the chip"),
]

rows = "".join(
    f'<li><span class="num" style="background:{c}">{n}</span>'
    f'<span class="what">{a} <i>&rarr;</i> {b}<small>{note}</small></span>'
    f'<span class="box"></span><span class="box"></span></li>'
    for n, c, a, b, note in JOINTS)

ORDER = [
    ("Unplug everything first", "No USB, no battery, and never the LiPo. Nothing is powered while the iron is out."),
    ("OLED before touch pad", "Do wires 1-4, plug in USB and run the firmware. A screen that lights up proves four joints at once."),
    ("Then wires 5-7", "Plug in again and run <code>firmware/touch_test</code>. The screen tells you what GPIO 3 reads."),
    ("Heat the pad, not the solder", "Tip on pad and wire for a second, feed solder in at the join, solder away first, iron away second."),
    ("4 seconds, then stop", "Longer and the copper pad can lift off the board. Let it cool and try again."),
    ("Tug every joint", "A finished joint is a shiny cone, not a ball. Pull the wire gently; if it moves, reheat it."),
]
order = "".join(f'<li><b class="h">{h}</b>{t}</li>' for h, t in ORDER)

TRAPS = [
    ("SDA and SCK swapped", "Blank screen, serial says no screen at 0x3C. Wire 3 goes to GPIO 8, wire 4 to GPIO 9."),
    ("Wire 7 on 3.3 instead of 3", "The pad's LED lights but nothing reacts, or it reads touched forever. GPIO 3 is the fifth bottom pad, two along from 3.3."),
    ("VCC on 5V", "Both modules run on <b>3.3</b>. 5V is only for the battery feed through the diode."),
    ("Solder bridge between pads", "The pads are 2.54 mm apart. Look along the row against the light; drag the iron away between two pins to clear a bridge."),
]
traps = "".join(f'<li><b class="h">{h}</b>{t}</li>' for h, t in TRAPS)

HTML = f"""<!doctype html><meta charset="utf-8">
<title>Soldering: display, ESP, touch pad</title>
<style>
 @import url('https://fonts.googleapis.com/css2?family=IBM+Plex+Sans:wght@400;500;600;700&family=IBM+Plex+Mono:wght@400;600&display=swap');
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 6px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 22px;max-width:980px}}
 .lede b{{color:{INK}}}
 svg{{width:100%;height:auto;display:block;margin:0 0 10px}}
 h2{{font-size:24px;margin:30px 0 12px;letter-spacing:-.01em}}
 .grid{{display:grid;grid-template-columns:1.25fr 1fr;gap:34px;align-items:start}}
 ul{{list-style:none;margin:0;padding:0}}
 .joints li{{display:grid;grid-template-columns:auto 1fr auto auto;gap:12px;align-items:center;
   border:1px solid #dfe3ea;border-radius:10px;padding:9px 12px;margin-bottom:7px}}
 .num{{width:30px;height:30px;border-radius:50%;color:#fff;font-weight:700;font-size:16px;
   display:grid;place-items:center}}
 .what{{font-size:18px}} .what i{{color:{MUTED};font-style:normal;padding:0 6px}}
 .what small{{display:block;font-size:13px;color:{MUTED};font-weight:500;margin-top:1px}}
 .box{{width:24px;height:24px;border:2px solid #c3c9d4;border-radius:5px}}
 .hdr{{display:grid;grid-template-columns:1fr auto;font-size:13px;color:{MUTED};
   padding:0 14px 6px;font-weight:600;letter-spacing:.03em}}
 .steps li{{font-size:16.5px;line-height:1.45;padding:9px 0 9px 30px;position:relative;
   border-bottom:1px solid #eceff4}}
 .steps li:before{{content:"";position:absolute;left:4px;top:17px;width:10px;height:10px;
   border-radius:50%;background:#1b8a4b}}
 .steps b.h{{display:block;font-size:17px}}
 .traps li:before{{background:#d7372b}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;
   padding:1px 5px;border-radius:4px}}
 .card{{margin-top:18px;border:1px solid #dfe3ea;border-left:5px solid #1b8a4b;
   border-radius:10px;padding:14px 16px;background:#f7fbf8}}
 .card b{{font-size:17px}} .card p{{margin:6px 0 0;font-size:15.5px;line-height:1.5;color:#39414e}}
 .foot{{margin-top:26px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED}}}
</style>
<body>
<h1>Soldering the display, the ESP and the touch pad</h1>
<p class="lede">Seven wires, that is the whole job. <b>Boards flat, USB-C to the left</b>, and the wires
land on the pads exactly as drawn. Pin numbers come from <code>firmware/bag_clip/config.h</code>
&mdash; SDA 8, SCK 9, touch 3. Battery, diode and buzzer are a separate step and are not shown here.</p>
{SVG}
<div class="grid">
 <div>
  <h2>The seven joints</h2>
  <div class="hdr"><span>wire</span><span>soldered &nbsp; tugged</span></div>
  <ul class="joints">{rows}</ul>
  <div class="card">
   <b>Before you plug anything in</b>
   <p>Multimeter on continuity (the beep). Touch <code>3.3</code> and <code>G</code> on the ESP:
   a short chirp that stops is a capacitor charging, a steady beep is a solder bridge.
   Then check each wire beeps between the two pads it is meant to join, and <i>only</i> those two.</p>
   <p>The firmware is built for the 1.3" SH1106 screen. If the screen stays blank with perfect joints, check the wiring and <code>OLED_ADDR</code> in <code>config.h</code>.</p>
  </div>
 </div>
 <div>
  <h2>Order of work</h2>
  <ul class="steps">{order}</ul>
  <h2>The four that catch people</h2>
  <ul class="steps traps">{traps}</ul>
 </div>
</div>
<p class="foot">ESP32-C3 bag clip &middot; sheet 3 of 3. Sheets 1 and 2: <code>soldering_1_steps.png</code>,
<code>soldering_2_jobs.png</code>. Interactive version with clickable wires: <code>docs/wiring.html</code>.
Regenerate: <code>python3 tools/make_solder_wiring.py</code></p>
</body>"""

page = OUT + "/page3.html"
open(page, "w").write(HTML)
print("page3 written")

SHOT = """const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch();
  const [src, out] = process.argv.slice(2);
  const p = await b.newPage({ viewport: { width: 1500, height: 1400 }, deviceScaleFactor: 2 });
  await p.goto('file://' + src);
  await p.waitForTimeout(600);
  await p.screenshot({ path: out, fullPage: true });
  await b.close();
})();"""
js = OUT + "/_shot3.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/soldering_3_wiring.png"], check=True)
    print("PNG written to", OUT + "/soldering_3_wiring.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
