#!/usr/bin/env python3
"""Flat top-down bench-wiring drawing (Stage A) -> docs/images/bench_wiring.svg

Photo-like 2D view: half-size breadboard seen from above, USB-C at the top,
exactly as it sits on the desk. No rotation to do in your head.

Stage A needs 7 male-female jumper wires and no power strips: every ESP32 pin
plugged into the breadboard already has 4 spare holes in its own 5-hole group,
so 3.3V and GND are shared there.
"""
import os

P = 16                      # 0.1 inch hole pitch, in drawing units
BX0, BX1 = 150, 450         # breadboard left / right edge
BY0 = 24                    # breadboard top edge
COL1 = 44                   # y of column 1
NCOL = 14                   # columns drawn before the cut
CUT = COL1 + (NCOL - 1) * P + 10
BY1 = CUT + 10

# row x positions (A-E left half, F-J right half; the two halves are separate nets)
RAIL_L = {"-": 162, "+": 178}
ROW = {"A": 210, "B": 226, "C": 242, "D": 258, "E": 274,
       "F": 322, "G": 338, "H": 354, "I": 370, "J": 386}
RAIL_R = {"-": 418, "+": 434}

def coly(n):
    return COL1 + (n - 1) * P

# ESP32-C3 SuperMini: 8 pins per side, left row in C, right row in G (0.6 in apart)
LEFT  = ["5V", "G", "3V3", "4", "3", "2", "1", "0"]
RIGHT = ["5", "6", "7", "8", "9", "10", "20", "21"]
EBX0, EBX1 = 233, 347
EBY0, EBY1 = 32, 174

WIRE = {"pwr": "#d8342a", "gnd": "#22272e", "sda": "#e0a21b",
        "scl": "#2f6fd0", "sig": "#1f9d57"}

o = []
A = o.append

A('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 560 492" '
  'role="img" aria-label="Top-down drawing of the Stage A bench wiring: '
  'ESP32-C3 SuperMini on a breadboard, seven wires to the OLED and touch pad.">')
A('<defs>'
  '<filter id="sh" x="-30%" y="-30%" width="160%" height="160%">'
  '<feDropShadow dx="0" dy="1.5" stdDeviation="1.6" flood-opacity="0.28"/></filter>'
  '</defs>')
A(f'<rect x="0" y="0" width="560" height="492" fill="#eceae3"/>')

# ---------- breadboard ----------
A(f'<rect x="{BX0}" y="{BY0}" width="{BX1-BX0}" height="{BY1-BY0}" rx="5" '
  f'fill="#fbfaf5" stroke="#c9c3b2" stroke-width="1.5" filter="url(#sh)"/>')
# power rails: drawn because they are on the real board, greyed because unused here
for side, rails in (("L", RAIL_L), ("R", RAIL_R)):
    for sign, x in rails.items():
        col = "#d9534f" if sign == "+" else "#3b6ea5"
        A(f'<line x1="{x}" y1="{COL1-14}" x2="{x}" y2="{CUT-6}" stroke="{col}" '
          f'stroke-width="1" opacity="0.3"/>')
        for n in range(1, NCOL + 1):
            A(f'<circle cx="{x}" cy="{coly(n)}" r="2.1" fill="#dcd7c8"/>')
# ravine
A(f'<rect x="282" y="{BY0+4}" width="32" height="{BY1-BY0-8}" fill="#f1efe6" '
  f'stroke="#ddd8c9" stroke-width="1"/>')
# the 5-hole group each used pin belongs to, tinted so the pin and its
# spare holes read as one connection
NETS = [("A", "E", 2, "gnd"), ("A", "E", 3, "pwr"), ("A", "E", 5, "sig"),
        ("F", "J", 4, "sda"), ("F", "J", 5, "scl")]
for r0, r1, n, key in NETS:
    x0, x1 = ROW[r0] - 8, ROW[r1] + 8
    A(f'<rect x="{x0}" y="{coly(n)-7.5}" width="{x1-x0}" height="15" rx="7.5" '
      f'fill="{WIRE[key]}" opacity="0.22"/>')
# the 10 signal rows
for r, x in ROW.items():
    for n in range(1, NCOL + 1):
        A(f'<circle cx="{x}" cy="{coly(n)}" r="2.3" fill="#cfc9b6"/>')
# nothing here: the net tints are drawn above, before the holes
# cut edge
A(f'<line x1="{BX0+3}" y1="{CUT}" x2="{BX1-3}" y2="{CUT}" stroke="#b9b2a0" '
  f'stroke-width="1.4" stroke-dasharray="7 5"/>')
A(f'<text x="{(BX0+BX1)/2}" y="{BY1+34}" font-size="9.5" fill="#8a8373" '
  f'text-anchor="middle">board carries on to column 30 — all of it unused</text>')
# row letters + column numbers
for r, x in ROW.items():
    A(f'<text x="{x}" y="{BY1+16}" font-size="10" fill="#8a8373" '
      f'text-anchor="middle" font-weight="600" stroke="#eceae3" stroke-width="3" '
      f'paint-order="stroke">{r}</text>')
for sign, x in RAIL_L.items():
    A(f'<text x="{x}" y="{BY1+16}" font-size="10" fill="#8a8373" text-anchor="middle">{sign}</text>')
for sign, x in RAIL_R.items():
    A(f'<text x="{x}" y="{BY1+16}" font-size="10" fill="#8a8373" text-anchor="middle">{sign}</text>')
for n in (1, 5, 10, 14):
    A(f'<text x="{BX1+8}" y="{coly(n)+3.5}" font-size="9" fill="#8a8373">{n}</text>')

# ---------- ESP32-C3 SuperMini ----------
A(f'<rect x="{EBX0}" y="{EBY0}" width="{EBX1-EBX0}" height="{EBY1-EBY0}" rx="4" '
  f'fill="#2a2f36" filter="url(#sh)"/>')
A(f'<rect x="268" y="8" width="44" height="26" rx="4" fill="#b9bfc6" stroke="#8d949b"/>')
A(f'<text x="290" y="25" font-size="8.5" fill="#444" text-anchor="middle" '
  f'font-weight="700">USB-C</text>')
A(f'<text x="290" y="{EBY1-8}" font-size="9" fill="#9fb0c4" text-anchor="middle" '
  f'font-weight="600">ESP32-C3 SuperMini</text>')
USED = {"3V3": "pwr", "G": "gnd", "3": "sig", "8": "sda", "9": "scl"}
for i, name in enumerate(LEFT):
    y = coly(i + 1)
    on = name in USED
    A(f'<circle cx="{ROW["C"]}" cy="{y}" r="{4.6 if on else 3.4}" fill="#e8c266" '
      f'stroke="#8a6d1f" stroke-width="0.8"/>')
    if on:
        A(f'<circle cx="{ROW["C"]}" cy="{y}" r="7.4" fill="none" '
          f'stroke="{WIRE[USED[name]]}" stroke-width="2"/>')
    A(f'<text x="{ROW["C"]+11}" y="{y+3.6}" font-size="{10.5 if on else 9}" '
      f'fill="{"#fff" if on else "#8e979f"}" font-weight="{700 if on else 500}">{name}</text>')
for i, name in enumerate(RIGHT):
    y = coly(i + 1)
    on = name in USED
    A(f'<circle cx="{ROW["G"]}" cy="{y}" r="{4.6 if on else 3.4}" fill="#e8c266" '
      f'stroke="#8a6d1f" stroke-width="0.8"/>')
    if on:
        A(f'<circle cx="{ROW["G"]}" cy="{y}" r="7.4" fill="none" '
          f'stroke="{WIRE[USED[name]]}" stroke-width="2"/>')
    A(f'<text x="{ROW["G"]-11}" y="{y+3.6}" font-size="{10.5 if on else 9}" '
      f'fill="{"#fff" if on else "#8e979f"}" text-anchor="end" '
      f'font-weight="{700 if on else 500}">{name}</text>')

# ---------- TTP223 touch pad ----------
A('<rect x="30" y="55" width="90" height="90" rx="5" fill="#b8352c" filter="url(#sh)"/>')
A('<circle cx="68" cy="100" r="25" fill="none" stroke="#e8b0aa" stroke-width="1.6" '
  'stroke-dasharray="3 3"/>')
A('<text x="68" y="104" font-size="9" fill="#f6d9d5" text-anchor="middle" '
  'font-weight="700">TTP223</text>')
A('<text x="68" y="138" font-size="8.5" fill="#f0c4bf" text-anchor="middle">touch pad</text>')
A('<text x="75" y="163" font-size="8.5" fill="#8a8373" text-anchor="middle">pin order varies \u2014 go by the label</text>')
for lbl, y, key in (("GND", 80, "gnd"), ("VCC", 100, "pwr"), ("I/O", 120, "sig")):
    A(f'<circle cx="120" cy="{y}" r="4.4" fill="#e8c266" stroke="#8a6d1f" stroke-width="0.8"/>')
    A(f'<text x="112" y="{y+3.4}" font-size="9.5" fill="#fff" text-anchor="end" '
      f'font-weight="700">{lbl}</text>')

# ---------- 1.3 inch OLED ----------
A('<rect x="185" y="390" width="160" height="84" rx="4" fill="#1d3f6b" filter="url(#sh)"/>')
A('<rect x="196" y="408" width="138" height="56" rx="2" fill="#0b0f16"/>')
A('<text x="265" y="441" font-size="10" fill="#6ea8ff" text-anchor="middle" '
  'font-weight="600">1.3&#8221; OLED &#183; SH1106</text>')
for lbl, x, key in (("VCC", 200, "pwr"), ("GND", 240, "gnd"), ("SCK", 280, "scl"), ("SDA", 320, "sda")):
    A(f'<circle cx="{x}" cy="390" r="4.4" fill="#e8c266" stroke="#8a6d1f" stroke-width="0.8"/>')
    A(f'<text x="{x}" y="403" font-size="9.5" fill="#cfe0ff" text-anchor="middle" '
      f'font-weight="700">{lbl}</text>')

# ---------- the 7 wires ----------
wires = [
    (1, "pwr", f'M {ROW["A"]},{coly(3)} C 170,{coly(3)} 150,100 120,100'),   # 3V3 -> TTP VCC
    (2, "gnd", f'M {ROW["A"]},{coly(2)} C 180,{coly(2)} 152,80 120,80'),     # G   -> TTP GND
    (3, "sig", f'M {ROW["A"]},{coly(5)} C 176,{coly(5)} 150,120 120,120'),   # GPIO3 -> TTP I/O
    (4, "pwr", f'M {ROW["B"]},{coly(3)} C 226,230 204,300 200,390'),         # 3V3 -> OLED VCC
    (5, "gnd", f'M {ROW["B"]},{coly(2)} C 232,230 240,300 240,390'),         # G   -> OLED GND
    (6, "scl", f'M {ROW["I"]},{coly(5)} C 370,250 292,310 280,390'),         # GPIO9 -> OLED SCK
    (7, "sda", f'M {ROW["J"]},{coly(4)} C 390,250 334,310 320,390'),         # GPIO8 -> OLED SDA
]
for n, key, d in wires:
    A(f'<path d="{d}" fill="none" stroke="#f3f1ea" stroke-width="7" '
      f'stroke-linecap="round" opacity="0.85"/>')
    A(f'<path d="{d}" fill="none" stroke="{WIRE[key]}" stroke-width="4" '
      f'stroke-linecap="round"/>')
# plug dots + numbers at each breadboard end
ends = [(1, ROW["A"], coly(3)), (2, ROW["A"], coly(2)), (3, ROW["A"], coly(5)),
        (4, ROW["B"], coly(3)), (5, ROW["B"], coly(2)),
        (6, ROW["I"], coly(5)), (7, ROW["J"], coly(4))]
for n, x, y in ends:
    A(f'<circle cx="{x}" cy="{y}" r="4" fill="#2a2f36"/>')
labels = {1: (164, 92), 2: (150, 66), 3: (172, 117),
          4: (201, 330), 5: (239, 330), 6: (288, 330), 7: (328, 330)}
for n, (lx, ly) in labels.items():
    A(f'<circle cx="{lx}" cy="{ly}" r="9" fill="#fbfaf5" stroke="#2a2f36" stroke-width="1.5"/>')
    A(f'<text x="{lx}" y="{ly+3.6}" font-size="10.5" fill="#2a2f36" '
      f'text-anchor="middle" font-weight="700">{n}</text>')
# redraw the board labels on top of the wires so none of them is swallowed
for r, x in ROW.items():
    A(f'<text x="{x}" y="{BY1+16}" font-size="10" fill="#8a8373" text-anchor="middle" '
      f'font-weight="600" stroke="#eceae3" stroke-width="3" paint-order="stroke">{r}</text>')
A(f'<text x="{(BX0+BX1)/2}" y="{BY1+34}" font-size="9.5" fill="#8a8373" '
  f'text-anchor="middle" stroke="#eceae3" stroke-width="3" paint-order="stroke">'
  f'board carries on to column 30 \u2014 all of it unused</text>')
A('<text x="265" y="486" font-size="8.5" fill="#8a8373" text-anchor="middle">SCK is the same thing as SCL</text>')
A('</svg>')

svg = "\n".join(o)
here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = os.path.join(here, "docs", "images", "bench_wiring.svg")
with open(out, "w") as f:
    f.write(svg + "\n")
print(f"wrote {out} ({len(svg)} bytes)")
