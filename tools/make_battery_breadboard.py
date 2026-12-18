#!/usr/bin/env python3
"""Draw the battery and power circuit on a breadboard (docs/images/battery_breadboard.png).

    python3 tools/make_battery_breadboard.py [outdir]

A bench version of stage 5 (see tools/make_battery_sheet.py): LiPo -> TP4056 ->
slide switch -> 1N5819 -> ESP32-C3 5V, with the two 100 k battery-level resistors
on GPIO 4 and the ground return. For testing on the bench before the final soldered build.

The netlist is checked in code before anything is drawn: breadboard strips,
rails, component internals and jumpers are joined with union-find, and the
script stops if BAT, GND, 5V and GPIO 4 are not separate nets as intended.
Writes battery_breadboard.html and renders it to PNG with Playwright if node is available.
"""
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../docs/images"
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

INK = "#15181d"
MUTED = "#5b6472"
RED = "#d7372b"
BLACK = "#15181d"
YEL = "#e3a008"
ORANGE = "#ff7a45"
BLUE = "#1f5fb8"

# ------------------------------------------------------------------ geometry
COLS = "abcdefghij"
CX = {"a": 110, "b": 146, "c": 182, "d": 218, "e": 254,
      "f": 326, "g": 362, "h": 398, "i": 434, "j": 470}
ROW_Y0, ROW_STEP, ROWS = 150, 22, 20


def ry(r):
    return ROW_Y0 + (r - 1) * ROW_STEP


def hole_xy(name):
    """'d8' -> (218, y of row 8)."""
    return CX[name[0]], ry(int(name[1:]))


def strip_of(name):
    """Holes in one column and one group of five rows are joined."""
    col, row = name[0], int(name[1:])
    return f"{col}{(row - 1) // 5}"


RAIL_GND_Y, RAIL_5V_Y = 100, 124
RAIL_GND = "RG"
RAIL_5V = "R5"
RAIL_GND_X = [CX[c] for c in COLS]
RAIL_5V_X = [CX[c] for c in COLS]

# ------------------------------------------------------------------ netlist
# Parts that connect pins inside themselves: TP4056 joins B+ with OUT+ and B- with OUT-;
# the slide switch joins its centre pin to outer pin 1 while it is ON.
INTERNAL = [
    ("TP.B+", "TP.OUT+"),
    ("TP.B-", "TP.OUT-"),
    ("SW.c", "SW.o1"),
]

# Wires: (name, colour, from-node, to-node, waypoints in drawing coordinates)
# Node names: holes like 'd8', rails RAIL_GND / RAIL_5V, externals, and part pins.
WIRES = [
    ("W1", RED,    "LIPO+", "a7",   [(-40, 420), (110, 282)]),
    ("W2", BLACK,  "LIPO-", "b7",   [(-40, 480), (146, 282)]),
    ("W3", ORANGE, "d7",    "f7",   [(218, 282), (230, 318), (314, 318), (326, 282)]),
    ("W4", BLACK,  "e7",    RAIL_GND, [(254, 282), (254, RAIL_GND_Y)]),
    ("W5", BLACK,  "d19",   RAIL_GND, [(218, 546), (218, 557), (486, 557), (486, RAIL_GND_Y), (470, RAIL_GND_Y)]),
    ("W6", YEL,    "g12",   RAIL_5V,  [(362, 392), (362, 381), (452, 381), (452, RAIL_5V_Y), (470, RAIL_5V_Y)]),
    ("W7", BLACK,  "ESPGND", RAIL_GND, [(-40, 150), (110, RAIL_GND_Y)]),
    ("W8", YEL,    "ESP5V", RAIL_5V,  [(-40, 180), (110, RAIL_5V_Y)]),
    ("W9", BLUE,   "ESPG4", "d13",  [(-40, 210), (218, 414)]),
]

# Component legs that sit in holes (not connected by themselves).
PARTS_ON_HOLES = {
    "TP.B+": "a7", "TP.B-": "b7", "TP.OUT+": "d7", "TP.OUT-": "e7",
    "SW.c": "f7", "SW.o1": "g7", "SW.o2": "h7",
    "D.anode": "g9", "D.cathode": "g12",
    "R1.top": "d8", "R1.bot": "d13",
    "R2.top": "d14", "R2.bot": "d19",
}


class UF:
    def __init__(self):
        self.p = {}

    def find(self, x):
        self.p.setdefault(x, x)
        while self.p[x] != x:
            self.p[x] = self.p[self.p[x]]
            x = self.p[x]
        return x

    def union(self, a, b):
        ra, rb = self.find(a), self.find(b)
        if ra != rb:
            self.p[ra] = rb


def build_nets():
    uf = UF()
    # every hole in a strip is one node
    for col in COLS:
        for r in range(1, ROWS + 1):
            uf.union(f"{col}{r}", f"strip:{strip_of(col + str(r))}")
    # rails are continuous lines
    for c in COLS:
        uf.union(RAIL_GND, f"{c}-rail-gnd")
        uf.union(RAIL_5V, f"{c}-rail-5v")
    # parts that connect pins internally
    for a, b in INTERNAL:
        uf.union(a, b)
    # pins that sit in holes
    for pin, hole in PARTS_ON_HOLES.items():
        if pin in ("SW.o2",):
            continue
        uf.union(pin, hole)
    # wires join their two ends
    for _, _, a, b, _ in WIRES:
        uf.union(a, b)
    # external connections on the ESP and LiPo sides, already in WIRES
    return uf


def nets_check():
    uf = build_nets()
    name = {
        "BAT": uf.find("TP.B+"),
        "GND": uf.find(RAIL_GND),
        "5V": uf.find(RAIL_5V),
        "GPIO4": uf.find("R1.bot"),
    }
    # the battery side: LiPo+, TP OUT+, switch centre and outer 1, diode anode, R1 top
    assert uf.find("LIPO+") == name["BAT"], "LiPo + is not on the battery net"
    assert uf.find("f7") == name["BAT"], "switch centre is not on the battery net"
    assert uf.find("g7") == name["BAT"], "switch outer 1 is not on the battery net"
    assert uf.find("g9") == name["BAT"], "diode anode is not on the battery net"
    assert uf.find("R1.top") == name["BAT"], "R1 top is not on the battery net"
    # the ground side
    assert uf.find("LIPO-") == name["GND"], "LiPo - is not on ground"
    assert uf.find("e7") == name["GND"], "TP OUT- is not on ground"
    assert uf.find("R2.bot") == name["GND"], "R2 bottom is not on ground"
    assert uf.find("ESPGND") == name["GND"], "ESP GND is not on ground"
    # the 5V net
    assert uf.find("g12") == name["5V"], "diode cathode is not on 5V"
    assert uf.find("ESP5V") == name["5V"], "ESP 5V is not on 5V"
    # GPIO 4
    assert uf.find("ESPG4") == name["GPIO4"], "ESP GPIO 4 is not on the divider"
    assert uf.find("R2.top") == name["GPIO4"], "R2 top is not on the divider"
    # no shorts between nets
    nets = list(name.values())
    assert len(set(nets)) == len(nets), "two nets are shorted together"
    # the switch's outer 2 pin is not connected to anything
    assert uf.find("h7") != name["BAT"], "switch outer 2 should be empty"
    return name


NETS = nets_check()
print("netlist OK: BAT, GND, 5V and GPIO 4 are separate nets")


# ------------------------------------------------------------------ svg pieces
def T(x, y, s, size=15, fill=INK, weight=600, anchor="start", halo=True):
    extra = ' stroke="#fff" stroke-width="4" paint-order="stroke"' if halo else ""
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}"{extra}>{s}</text>')


def hole(x, y, r=4):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="#9aa3ad"/>'


def pin(x, y, col, r=6):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{col}" stroke="#1b1f27" stroke-width="1.5"/>'


def wire_path(pts, col, w=5):
    d = "M " + " L ".join(f"{x} {y}" for x, y in pts)
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


parts = []
TOP = []   # text labels drawn after the jumper wires, so no wire covers them

# board
parts.append('<rect x="84" y="80" width="412" height="520" rx="10" fill="#eef1f4" stroke="#c8ced6" stroke-width="2"/>')
parts.append('<rect x="296" y="140" width="30" height="460" fill="#d6dbe2"/>')   # centre channel

# rails
parts.append(f'<line x1="106" y1="{RAIL_GND_Y}" x2="474" y2="{RAIL_GND_Y}" stroke="{BLUE}" stroke-width="3"/>')
parts.append(f'<line x1="106" y1="{RAIL_5V_Y}" x2="474" y2="{RAIL_5V_Y}" stroke="{RED}" stroke-width="3"/>')
for x in RAIL_GND_X:
    parts.append(hole(x, RAIL_GND_Y, 3.5))
    parts.append(hole(x, RAIL_5V_Y, 3.5))
parts.append(T(474, RAIL_GND_Y - 6, "GND", 12, BLUE, 700, "end", halo=False))
parts.append(T(474, RAIL_5V_Y - 6, "5V", 12, RED, 700, "end", halo=False))

# column letters and holes
for c in COLS:
    parts.append(T(CX[c], 142, c, 12, MUTED, 700, "middle", halo=False))
    for r in range(1, ROWS + 1):
        parts.append(hole(CX[c], ry(r)))
for r in (1, 5, 10, 15, 20):
    parts.append(T(68, ry(r) + 4, str(r), 12, MUTED, 600, "end", halo=False))

# parts drawn over the holes
# TP4056 module
parts.append('<rect x="100" y="186" width="170" height="70" rx="8" fill="#f4f6f9" stroke="#5b6472" stroke-width="2"/>')
parts.append(T(185, 212, "TP4056 charger", 14, INK, 700, "middle", halo=False))
parts.append(T(185, 232, "(Type-C)", 12, MUTED, 500, "middle", halo=False))
for x, lab in [(110, "B+"), (146, "B-"), (218, "OUT+"), (254, "OUT-")]:
    TOP.append(T(x, 276, lab, 11, INK, 700, "middle"))

# slide switch
parts.append('<rect x="310" y="266" width="104" height="32" rx="6" fill="#ffffff" stroke="#5b6472" stroke-width="2"/>')
parts.append(T(362, 258, "slide switch", 13, INK, 700, "middle"))
parts.append(pin(326, 282, "#d4af37"))
parts.append(pin(362, 282, "#d4af37"))
parts.append(pin(398, 282, "#9aa3ad"))
parts.append(T(398, 314, "empty", 11, MUTED, 500, "middle"))

# 1N5819 diode, vertical, striped end at the bottom (cathode)
parts.append('<rect x="354" y="326" width="16" height="66" rx="3" fill="#3b4251"/>')
parts.append('<rect x="354" y="378" width="16" height="14" rx="2" fill="#d8dde4"/>')
TOP.append(T(380, 346, "1N5819", 12, INK, 700, halo=True))
TOP.append(T(380, 362, "stripe = cathode", 11, MUTED, 500))

# R1 and R2 (100 k each)
parts.append('<rect x="212" y="304" width="12" height="110" rx="4" fill="#e7c28a" stroke="#8a5a16" stroke-width="2"/>')
TOP.append(T(200, 362, "R1 100k", 13, BLUE, 700, "end"))
parts.append('<rect x="212" y="436" width="12" height="110" rx="4" fill="#e7c28a" stroke="#8a5a16" stroke-width="2"/>')
TOP.append(T(200, 494, "R2 100k", 13, BLUE, 700, "end"))

# ESP32-C3 off the board, to the left
parts.append('<rect x="-150" y="112" width="110" height="112" rx="8" fill="#1b2029"/>')
parts.append(T(-95, 136, "ESP32-C3", 13, "#ffffff", 700, "middle", halo=False))
parts.append(T(-54, 154, "GND", 12, "#aeb6c2", 700, "end", halo=False))
parts.append(T(-54, 184, "5V", 12, "#ffd166", 700, "end", halo=False))
parts.append(T(-54, 214, "GPIO 4", 12, "#ffd166", 700, "end", halo=False))
parts.append(pin(-40, 150, BLACK, 6))
parts.append(pin(-40, 180, YEL, 6))
parts.append(pin(-40, 210, BLUE, 6))

# LiPo off the board, to the left
parts.append('<rect x="-150" y="400" width="110" height="100" rx="8" fill="#e9edf3" stroke="#9aa3b0" stroke-width="2"/>')
parts.append(T(-95, 446, "LiPo", 14, INK, 700, "middle", halo=False))
parts.append(T(-95, 466, "450 mAh", 12, MUTED, 500, "middle", halo=False))
parts.append(T(-54, 424, "+", 16, RED, 700, "end", halo=False))
parts.append(T(-54, 484, "−", 16, BLACK, 700, "end", halo=False))
parts.append(pin(-40, 420, RED, 6))
parts.append(pin(-40, 480, BLACK, 6))

# wires, drawn under the component bodies so the bodies sit on top
for _, col, a, b, pts in WIRES:
    parts.append(wire_path(pts, col, 5))   # jumpers sit on top of the board and parts

parts.extend(TOP)

# pin dots on the parts' ends and wire ends into holes
for x, y in [(110, 282), (146, 282), (218, 282), (254, 282)]:
    parts.append(pin(x, y, "#d4af37", 5))

# legend
parts.append(T(84, 640, "Blue rail = GND. Red rail = 5V.", 13, MUTED, 500, halo=False))
parts.append(T(84, 658, "Holes in one column and one group of five rows are joined.", 13, MUTED, 500, halo=False))
parts.append(T(84, 676, "The ESP sits off the board to the left.", 13, MUTED, 500, halo=False))

SVG = (f'<svg viewBox="-160 40 680 650" role="img" aria-label="Breadboard: battery, TP4056, switch, diode, '
       f'battery-level divider on GPIO 4, and the ESP32-C3 wires">' + "\n".join(parts) + "</svg>")

WIRE_ROWS = [
    ("W1", RED, "LiPo +", "TP4056 B+ (row 7, column a)"),
    ("W2", BLACK, "LiPo −", "TP4056 B− (row 7, column b)"),
    ("W3", ORANGE, "TP4056 OUT+ (d7)", "slide switch centre (f7)"),
    ("W4", BLACK, "TP4056 OUT− (e7)", "GND rail (blue, top)"),
    ("W5", BLACK, "R2 bottom (d19)", "GND rail (blue, top)"),
    ("W6", YEL, "diode cathode (g12), striped end", "5V rail (red, top)"),
    ("W7", BLACK, "ESP GND", "GND rail (blue, top)"),
    ("W8", YEL, "ESP 5V", "5V rail (red, top)"),
    ("W9", BLUE, "ESP GPIO 4", "R1 bottom (d13), R2 top (d14)"),
]
wire_table = "".join(
    f'<tr><td><span class="sw" style="background:{c}"></span>{n}</td><td>{a}</td><td>&rarr;</td><td>{b}</td></tr>'
    for n, c, a, b in WIRE_ROWS)

PARTS_TABLE = [
    ("TP4056", "a7, b7, d7, e7", "B+, B−, OUT+, OUT−. Its pads need wires or headers soldered on first."),
    ("Slide switch", "f7, g7, h7", "centre f7 on, outer g7 to the diode. Outer h7 stays empty."),
    ("1N5819", "anode g9, cathode g12", "striped end (cathode) goes to 5V."),
    ("R1 100 kΩ", "d8 to d13", "from the battery net down to the GPIO 4 strip."),
    ("R2 100 kΩ", "d14 to d19", "from GPIO 4 down to the GND rail."),
]
parts_rows = "".join(f'<tr><td><b>{p}</b></td><td>{h}</td><td>{n}</td></tr>' for p, h, n in PARTS_TABLE)

HTML = f"""<!doctype html><meta charset="utf-8">
<title>Battery on a breadboard</title>
<style>
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 20px;max-width:1080px;line-height:1.45}}
 .lede b{{color:{INK}}}
 .pic svg{{width:100%;height:auto;display:block;background:#fff;border:2px solid #dfe3ea;border-radius:12px}}
 .grid{{display:grid;grid-template-columns:1fr 1fr;gap:34px;align-items:start;margin-top:24px}}
 h2{{font-size:22px;margin:0 0 10px;letter-spacing:-.01em}}
 table{{border-collapse:collapse;width:100%;font-size:15.5px}}
 td{{padding:7px 8px;border-bottom:1px solid #e6eaf0;vertical-align:top}}
 .sw{{display:inline-block;width:14px;height:14px;border-radius:3px;margin-right:8px;vertical-align:middle}}
 .warn{{border-left:5px solid {RED};background:#fdf4f3;padding:12px 16px;margin-top:22px;font-size:15.5px;line-height:1.5;border-radius:6px}}
 .foot{{margin-top:24px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED};line-height:1.5}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}}
</style>
<body>
<h1>Battery on a breadboard</h1>
<p class="lede"><b>A bench test of the stage 5 circuit before soldering.</b> The LiPo goes through the TP4056 and the slide switch to the diode and the ESP's 5V pin.
Two 100 k&Omega; resistors read half the battery voltage on GPIO 4. The breadboard is for testing only; the final clip uses the soldered wiring from the battery sheet.</p>
<div class="pic">{SVG}</div>
<div class="grid">
 <div>
  <h2>Jumper wires</h2>
  <table>{wire_table}</table>
 </div>
 <div>
  <h2>Parts and where they sit</h2>
  <table>{parts_rows}</table>
 </div>
</div>
<div class="warn"><b>Before you connect the LiPo:</b> the TP4056 has pads, not pins, so solder headers or wires onto it first.
Keep the switch OFF until every jumper is checked with a multimeter. Never let a jumper touch two rails at once, and never connect the battery straight to the ESP without the diode.</div>
<p class="foot">Source: <code>tools/make_battery_breadboard.py</code>. The netlist is checked in code before drawing. Regenerate: <code>python3 tools/make_battery_breadboard.py</code>.</p>
</body>"""

page = OUT + "/battery_breadboard.html"
open(page, "w").write(HTML)
print("battery_breadboard.html written")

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
js = OUT + "/_shot_bb.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/battery_breadboard.png"], check=True)
    print("PNG written to", OUT + "/battery_breadboard.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
