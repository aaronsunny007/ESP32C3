#!/usr/bin/env python3
"""Draw the final soldering sheets: every part of the clip on one picture, plus the steps.

    python3 tools/make_final_solder.py [outdir]

Writes to docs/images/ (or outdir):
  final_solder_1_wiring.png   the whole clip on one picture, connections numbered 1-17
  final_solder_2_steps.png    the same numbers as steps, with the meter checks and tests
  final_solder_guide.pdf      both, for printing

Pins come from firmware/bag_clip/config.h. The ESP32-C3 SuperMini (HW-466AB) is drawn from its
BACK, the face the wires are soldered on: USB-C left puts the 5V row at the bottom. From the chip
side, USB-C left, the 5V row is at the top. Needs node + Playwright.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else HERE + "/../docs/images")
os.makedirs(OUT, exist_ok=True)

INK, MUTED, PAPER = "#15181d", "#4f5866", "#ffffff"
RED, BLACK, GREEN, YELLOW = "#d7372b", "#1e1e1e", "#17874a", "#d99a00"
VIOLET, PINK, ORANGE, BLUE = "#6d3df0", "#d0338f", "#e8590c", "#1769c9"
COPPER, RIM, HOLE = "#d6973a", "#8a5a16", "#0d1117"

s = []          # svg pieces, drawn in order


def T(x, y, t, size=24, fill=INK, w=600, a="start"):
    s.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{w}" fill="{fill}" text-anchor="{a}">{t}</text>')


def box(x, y, w, h, fill, stroke="none", r=12, sw=2, extra=""):
    s.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>')


def wire(pts, col, w=9):
    d = "M" + " L".join(f"{x} {y}" for x, y in pts)
    st = 'fill="none" stroke-linejoin="round" stroke-linecap="round"'
    s.append(f'<path d="{d}" {st} stroke="{PAPER}" stroke-width="{w + 9}" stroke-linecap="butt"/>')
    s.append(f'<path d="{d}" {st} stroke="{col}" stroke-width="{w}"/>')


def pad(x, y, r=15):
    s.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{COPPER}" stroke="{RIM}" stroke-width="2.5"/>'
             f'<circle cx="{x}" cy="{y}" r="{r * .38}" fill="{HOLE}"/>')


def dot(x, y, col, r=13):
    s.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{col}" stroke="#fff" stroke-width="3"/>')


def num(x, y, n, col):
    s.append(f'<circle cx="{x}" cy="{y}" r="22" fill="{col}" stroke="#fff" stroke-width="4"/>'
             f'<text x="{x}" y="{y + 9}" font-size="25" font-weight="800" fill="#fff" text-anchor="middle">{n}</text>')


def resistor(x, y, bands, w=92):
    """Horizontal resistor centred on x, y."""
    box(x - w / 2, y - 18, w, 36, "#ead9b5", "#9a8150", 14)
    for i, c in enumerate(bands):
        s.append(f'<rect x="{x - w / 2 + 16 + i * 17}" y="{y - 17}" width="8" height="34" fill="{c}"/>')


BROWN, GOLD, YEL = "#7a4319", "#c79a2b", "#f2c200"
K100 = [BROWN, "#111", YEL, GOLD]
R100 = [BROWN, "#111", BROWN, GOLD]

# ---------------------------------------------------------------- positions
PX = [716 + 64 * i for i in range(8)]
TOP = dict(zip(["5", "6", "7", "8", "9", "10", "20", "21"], PX))
BOT = dict(zip(["5V", "G", "3.3", "4", "3", "2", "1", "0"], PX))
YT, YB = 740, 960
OL = dict(GND=690, VCC=770, SCL=850, SDA=930)      # order printed on the fitted 1.3" screen
OY = 400
G_Y, V_Y, IO_Y = 1100, 1170, 1040       # black join row, 3.3 V join row, touch signal row
TX = 1440                               # touch pads

# ---------------------------------------------------------------- boards (under the wires)
# OLED, from the back
box(560, 90, 500, 350, "#1c4a9c", "#0e2c63", 14)
T(810, 150, "1.3\" SCREEN", 34, "#fff", 800, "middle")
T(810, 188, "seen from the BACK", 25, "#cfe0ff", 600, "middle")
box(640, 215, 340, 100, "#163c80", "#4d7bd0", 8, 2, 'stroke-dasharray="8 7"')
T(810, 274, "glass is on the other side", 22, "#a9c5f5", 500, "middle")

# ESP32 back
box(640, 700, 590, 300, "#1b2028", "#000", 14)
box(596, 790, 80, 120, "#aab2bd", "#6c7480", 12)
T(588, 858, "USB-C", 25, MUTED, 700, "end")
T(955, 838, "ESP32-C3 SuperMini", 32, "#fff", 800, "middle")
T(955, 876, "seen from the BACK (chip is underneath)", 22, "#c3cad6", 500, "middle")

# touch board
box(1400, 990, 330, 270, "#a32222", "#6b1010", 14)
box(1540, 1012, 170, 170, "#b93636", "#ffb9b9", 10, 2, 'stroke-dasharray="8 7"')
T(1625, 1092, "TOUCH", 25, "#fff", 800, "middle")
T(1625, 1122, "PAD", 25, "#fff", 800, "middle")
T(1565, 1236, "A and B: no solder", 23, "#ffdede", 600, "middle")
T(1400, 972, "TTP223 touch board", 28, INK, 800)

# buzzer
s.append('<circle cx="1590" cy="650" r="92" fill="#c9a24a" stroke="#7d6120" stroke-width="3"/>'
         '<circle cx="1590" cy="650" r="58" fill="#e9e4d8" stroke="#a79c80" stroke-width="2"/>')
T(1590, 642, "PASSIVE", 21, INK, 800, "middle")
T(1590, 668, "buzzer", 21, INK, 600, "middle")
T(1400, 530, "Buzzer (optional)", 28, INK, 800)

# charger
box(130, 1375, 300, 270, "#1f5fb0", "#0e3568", 14)
box(98, 1450, 74, 116, "#aab2bd", "#6c7480", 12)
T(130, 1355, "TP4056 charger", 28, INK, 800)
box(200, 1420, 70, 36, "#111", "#d9e6ff", 4, 3)
T(235, 1446, "R3", 22, "#fff", 700, "middle")
T(186, 1500, "charge", 21, "#dbe8ff", 600)
T(186, 1526, "here", 21, "#dbe8ff", 600)

# switch
box(560, 1465, 212, 66, "#c4cad3", "#6c7480", 8)
box(660, 1531, 44, 32, "#2a2f37", "#000", 5)
T(560, 1600, "Slide switch", 28, INK, 800)

# battery
box(620, 1650, 420, 150, "#dfe4ec", "#8a94a3", 14)
T(830, 1716, "LiPo BATTERY", 32, INK, 800, "middle")
T(830, 1756, "3.7 V 450 mAh: solder LAST", 24, RED, 800, "middle")

# ---------------------------------------------------------------- wires
# 3.3 V
wire([(BOT["3.3"], YB), (BOT["3.3"], V_Y)], RED)
wire([(BOT["3.3"], V_Y), (490, V_Y), (490, 560), (OL["VCC"], 560), (OL["VCC"], OY)], RED)
wire([(BOT["3.3"], V_Y), (TX, V_Y)], RED)
# ground
wire([(430, G_Y), (430, 500), (OL["GND"], 500), (OL["GND"], OY)], BLACK)
wire([(430, G_Y), (TX, G_Y)], BLACK)
wire([(BOT["G"], YB), (BOT["G"], G_Y)], BLACK)
wire([(1590, 742), (1590, 880), (1330, 880), (1330, G_Y)], BLACK)
wire([(405, 1610), (450, 1610), (450, 1850), (1240, 1850), (1240, G_Y)], BLACK)
# screen data
wire([(TOP["8"], YT), (TOP["8"], 640), (OL["SDA"], 640), (OL["SDA"], OY)], GREEN)
wire([(TOP["9"], YT), (TOP["9"], 580), (OL["SCL"], 580), (OL["SCL"], OY)], YELLOW)
# touch signal
wire([(BOT["3"], YB), (BOT["3"], IO_Y), (TX, IO_Y)], VIOLET)
# buzzer
wire([(TOP["10"], YT), (TOP["10"], 650), (1498, 650)], PINK)
# battery reading
wire([(BOT["4"], YB), (BOT["4"], 1340)], BLUE)
wire([(716, 1340), (1240, 1340)], BLUE)
# power path
wire([(BOT["5V"], YB), (BOT["5V"], 1480)], ORANGE)
wire([(405, 1410), (652, 1410), (652, 1480)], ORANGE)
# battery leads
wire([(405, 1475), (530, 1475), (530, 1690), (620, 1690)], RED)
wire([(405, 1545), (490, 1545), (490, 1762), (620, 1762)], BLACK)

# ---------------------------------------------------------------- parts on the wires
resistor(1220, 650, R100)
T(1220, 612, "100 &#937;", 25, INK, 800, "middle")
resistor(826, 1340, K100)
T(826, 1392, "R1 100 k&#937;", 25, INK, 800, "middle")
resistor(1060, 1340, K100)
T(1060, 1392, "R2 100 k&#937;", 25, INK, 800, "middle")
# diode, vertical, stripe up towards the ESP32
box(696, 1205, 40, 84, "#23272e", "#000", 7)
box(696, 1213, 40, 15, "#f3f4f6", "none", 0)
T(680, 1231, "stripe UP, to 5V", 24, INK, 800, "end")
T(680, 1262, "1N5819 diode", 24, INK, 800, "end")
T(680, 1292, "plain end to switch", 22, MUTED, 600, "end")

# joins
dot(BOT["3.3"], V_Y, RED)
for x in (BOT["G"], 1240, 1330):
    dot(x, G_Y, BLACK)
dot(1240, 1340, BLACK)
dot(716, 1340, ORANGE)
dot(BOT["4"], 1340, BLUE)

# ---------------------------------------------------------------- pads and names (on top)
used_t, used_b = {"8", "9", "10"}, {"5V", "G", "3.3", "4", "3"}
for k, x in TOP.items():
    pad(x, YT)
    T(x, YT + 45, k, 27 if k in used_t else 22, "#ffd166" if k in used_t else "#8791a0", 800 if k in used_t else 500, "middle")
for k, x in BOT.items():
    pad(x, YB)
    T(x, YB - 28, k, 27 if k in used_b else 22, "#ffd166" if k in used_b else "#8791a0", 800 if k in used_b else 500, "middle")
for k, x in OL.items():
    pad(x, OY)
    T(x, OY - 28, k, 25, "#fff", 800, "middle")
for k, y in (("I/O", IO_Y), ("GND", G_Y), ("VCC", V_Y)):
    pad(TX, y)
    T(TX + 24, y + 9, k, 25, "#fff", 800)
for k, y in (("OUT+", 1410), ("B+", 1475), ("B&#8722;", 1545), ("OUT&#8722;", 1610)):
    pad(405, y)
    T(380, y + 9, k, 25, "#fff", 800, "end")
for x in (588, 652, 716):
    pad(x, 1480, 12)
T(576, 1451, "empty", 20, MUTED, 700, "middle")
s.append('<text x="1484" y="640" font-size="30" font-weight="800" text-anchor="end">+</text>'
         '<text x="1612" y="778" font-size="32" font-weight="800">&#8722;</text>')
T(612, 1684, "+", 32, RED, 800, "end")
T(612, 1794, "&#8722;", 32, INK, 800, "end")

# ---------------------------------------------------------------- numbers
num(490, 720, 1, RED)
num(430, 640, 2, BLACK)
num(930, 520, 3, GREEN)
num(850, 490, 4, YELLOW)
num(1130, V_Y, 5, RED)
num(1390, G_Y, 6, BLACK)
num(1130, IO_Y, 7, VIOLET)
num(1120, 650, 8, PINK)
num(1460, 880, 9, BLACK)
num(560, 1410, 10, ORANGE)
num(716, 1140, 11, ORANGE)
num(1000, 1850, 12, BLACK)
num(1240, 1500, 12, BLACK)
num(752, 1340, 13, BLUE)
num(BOT["4"], 1255, 14, BLUE)
num(1160, 1340, 15, BLUE)
num(530, 1575, 17, RED)
num(490, 1650, 16, BLACK)

# ---------------------------------------------------------------- call-outs
T(530, 1078, "black join", 24, INK, 800)
T(530, 1150, "3.3 join", 24, RED, 800)

# flipped view inset
box(60, 90, 400, 330, "#f5f7fa", "#cfd6e0", 14)
T(84, 130, "Which way up is the ESP32?", 25, INK, 800)
T(84, 164, "If you can see the chip, the", 22, MUTED, 500)
T(84, 192, "two rows swap places:", 22, MUTED, 500)
box(130, 212, 290, 130, "#1b2028", "#000", 8)
box(106, 250, 40, 54, "#aab2bd", "#6c7480", 6)
box(262, 256, 42, 42, "#444c58", "#8791a0", 4, 2, 'transform="rotate(45 283 277)"')
T(364, 285, "chip", 20, "#c3cad6", 600, "middle")
for i in range(8):
    for y in (226, 328):
        s.append(f'<circle cx="{166 + i * 33}" cy="{y}" r="7" fill="{COPPER}"/>')
for i, k in enumerate(["5V", "G", "3.3", "4", "3"]):
    T(166 + i * 33, 253, k, 16, "#ffd166", 800, "middle")
for i, k in ((3, "8"), (4, "9"), (5, "10")):
    T(166 + i * 33, 315, k, 16, "#ffd166", 800, "middle")
T(84, 374, "5V is always beside the USB socket.", 20, INK, 700)
T(84, 402, "Go by the printed names.", 21, INK, 700)

# key
box(1290, 1330, 450, 520, "#f5f7fa", "#cfd6e0", 14)
T(1316, 1374, "How to read it", 28, INK, 800)
dot(1336, 1416, BLACK)
T(1366, 1425, "dot = these are joined", 23, INK, 600)
wire([(1318, 1466), (1354, 1466)], RED, 8)
wire([(1336, 1448), (1336, 1484)], BLACK, 8)
T(1366, 1475, "gap = they only cross", 23, INK, 600)
for i, (c, a, b) in enumerate([
        (RED, "red", "3.3 V, and battery +"), (BLACK, "black", "ground (G)"),
        (ORANGE, "orange", "battery power to 5V"), (GREEN, "green", "screen SDA"),
        (YELLOW, "yellow", "screen SCL"), (VIOLET, "violet", "touch signal"),
        (BLUE, "blue", "battery reading"), (PINK, "pink", "buzzer")]):
    y = 1522 + i * 34
    s.append(f'<rect x="1318" y="{y - 13}" width="36" height="9" rx="4" fill="{c}"/>')
    T(1366, y, f'<tspan font-weight="800">{a}</tspan>: {b}', 22, INK, 500)
T(1316, 1808, "Pads in another order on yours?", 22, INK, 700)
T(1316, 1836, "Follow the names printed on it.", 22, INK, 700)

# warnings
box(1110, 90, 630, 330, "#fff1ef", "#e0584c", 14, 3)
T(1138, 134, "Never do these", 29, "#b3261e", 800)
for i, t in enumerate(["Battery wire on 3.3 or on 4: it kills the chip",
                       "Red and black battery leads touching",
                       "Solder with USB or the battery connected",
                       "Charge before R3 is changed (step 1)",
                       "The red-tin soldering paste on any board"]):
    y = 184 + i * 48
    s.append(f'<path d="M1140 {y - 16} l16 16 m0 -16 l-16 16" stroke="#b3261e" stroke-width="5" stroke-linecap="round"/>')
    T(1172, y, t, 24, INK, 600)

WIRING = (f'<svg viewBox="40 70 1720 1810" xmlns="http://www.w3.org/2000/svg" role="img" '
          f'aria-label="Wiring of every part of the clip">{"".join(s)}</svg>')

# ================================================================ sheet 2: steps


def n(k, col):
    return f'<i class="n" style="background:{col}">{k}</i>'


def rows(*r):
    return "<table>" + "".join(
        f'<tr><td class="b"></td><td>{n(k, c)}</td><td><b>{a}</b></td><td class="ar">&rarr;</td><td><b>{b}</b>'
        f'{"<small>" + note + "</small>" if note else ""}</td></tr>' for k, c, a, b, note in r) + "</table>"


def step(k, title, body, cls=""):
    return f'<section class="{cls}"><h2><span>{k}</span>{title}</h2>{body}</section>'


def test(t):
    return f'<p class="test"><b>Test.</b> {t}</p>'


JOINTS = """<svg viewBox="0 0 760 190" class="joints">
<g font-size="19" font-weight="700" text-anchor="middle">
<g><rect x="20" y="110" width="210" height="22" fill="#2f6b4f"/><rect x="90" y="103" width="70" height="8" fill="#d6973a"/>
<path d="M92 104 Q118 96 121 52 L129 52 Q132 96 158 104 Z" fill="#aeb6c2" stroke="#6c7480" stroke-width="2"/><path d="M125 20 V130" stroke="#d6973a" stroke-width="8"/>
<text x="125" y="162" fill="#17874a">GOOD: shiny cone</text></g>
<g><rect x="275" y="110" width="210" height="22" fill="#2f6b4f"/><rect x="345" y="103" width="70" height="8" fill="#d6973a"/>
<path d="M380 20 V130" stroke="#d6973a" stroke-width="8"/><circle cx="380" cy="72" r="31" fill="#aeb6c2" stroke="#6c7480" stroke-width="2"/>
<text x="380" y="162" fill="#b3261e">BAD: ball, not stuck</text></g>
<g><rect x="530" y="110" width="210" height="22" fill="#2f6b4f"/><rect x="570" y="103" width="50" height="8" fill="#d6973a"/><rect x="650" y="103" width="50" height="8" fill="#d6973a"/>
<path d="M595 20 V130 M675 20 V130" stroke="#d6973a" stroke-width="8"/><path d="M566 104 Q590 70 635 80 Q680 70 704 104 Z" fill="#aeb6c2" stroke="#6c7480" stroke-width="2"/>
<text x="635" y="162" fill="#b3261e">BAD: two pads bridged</text></g></g></svg>"""

LEFT = "".join([
    step(1, "Check the parts first", """
<ul><li><b>Charger resistor R3.</b> Find the tiny part marked <b>122</b> near the charger chip. It charges at about
1000 mA, too fast for a 450 mAh battery. Replace it with <b>4.7 k&#937;</b> (marked 472), which gives about 270 mA.
Can't do it? Ask a phone repair shop. Don't charge until it's done.</li>
<li><b>Diode.</b> It must be a real <b>1N5819</b>. Meter on diode mode, red probe on the plain end, black on the stripe:
<b>0.15 to 0.35</b> is right. About 0.6 or 0.7 is the wrong type (1N4007).</li>
<li><b>Resistors.</b> R1 and R2 each read <b>98 to 102 k&#937;</b>.</li>
<li><b>Buzzer.</b> The one you bought is <b>active</b>, so it can't play the tunes. Skip 8 and 9 until you have a passive one.</li></ul>""", "warn"),
    step(2, "Get the boards ready", """
<ul><li><b>ESP32 pins.</b> With the pin strips on, it's too thick for the case. Cut the black plastic between the pins,
then heat each pin and pull it out with pliers. Same for the screen if it has pins.</li>
<li><b>Red power light on the ESP32.</b> Heat it and flick it off. It drains the battery even in sleep.
Leave the blue one.</li>
<li><b>Wires.</b> Thin stranded wire, <b>6 to 8 cm</b>. Strip 3 mm and tin the ends.</li></ul>"""),
    step(3, "How to make each joint", JOINTS + """
<p>Push the wire in from the chip side and solder on the back. Hold the tip on the pad <b>and</b> the wire for 1 second, feed solder
into the join, take the solder away, then the iron. <b>3 seconds at most.</b> Trim the end, then tug it.</p>
<p><b>Slide heat-shrink on before</b> you solder the second end.</p>"""),
    step(4, "Make the two joins", """
<ul><li><b>Black join.</b> Twist these ends together with one short wire: screen, touch, OUT&#8722;, R2, buzzer.
Only the short wire goes to <b>G</b>.</li>
<li><b>3.3 join.</b> Same for the screen and touch red wires. The short wire goes to <b>3.3</b>.</li></ul>
<p>For the tests in steps 5 and 6, just twist the black join. Solder it and cover it with heat-shrink in step 8, once 12 and 15 are on it.</p>"""),
    step(5, "Screen", rows(
        (1, RED, "ESP 3.3", "Screen VCC", "2nd pin"), (2, BLACK, "ESP G", "Screen GND", "1st pin, the square one"),
        (3, GREEN, "ESP 8", "Screen SDA", ""), (4, YELLOW, "ESP 9", "Screen SCL", "")) +
        test("USB into the ESP32. The panda greeting shows. Unplug. &ldquo;Battery low&rdquo; is normal here until 13 to 15 are on.")),
])

RIGHT = "".join([
    step(6, "Touch board", rows(
        (5, RED, "ESP 3.3", "Touch VCC", ""), (6, BLACK, "ESP G", "Touch GND", ""),
        (7, VIOLET, "ESP 3", "Touch I/O", "3, not 3.3")) +
        test("USB in. A tap moves the greeting on. Unplug.")),
    step(7, "Buzzer, only if it's passive", rows(
        (8, PINK, "ESP 10", "100 &#937;, then buzzer +", ""), (9, BLACK, "Buzzer &#8722;", "ESP G", ""))),
    step(8, "Power path (battery still off)", rows(
        (10, ORANGE, "Charger OUT+", "Switch middle pin", ""),
        (11, ORANGE, "Switch outer pin", "Diode, then ESP 5V", "plain end to switch, stripe to 5V"),
        (12, BLACK, "Charger OUT&#8722;", "ESP G", ""),
        (13, BLUE, "Switch outer pin", "R1", "same pin as 11"),
        (14, BLUE, "R1 + R2 twisted", "ESP 4", ""),
        (15, BLUE, "R2 other end", "ESP G", ""))),
    step(9, "Meter check before the battery", """
<p>USB out. Beep mode, switch <b>on</b>, then <b>off</b>. <b>None of these may beep steadily:</b></p>
<ul class="chk"><li>OUT+ to OUT&#8722;</li><li>B+ to B&#8722;</li><li>ESP 5V to G</li><li>ESP 3.3 to G</li><li>Switch outer pin to G</li></ul>
<p>A short chirp is fine. A steady beep is a short: find it first.</p>""", "warn"),
    step(10, "Battery, last of all", """
<p>Switch <b>OFF</b>, no USB. Meter the leads: red to black reads <b>+3.6 to 4.2&nbsp;V</b>.
Do one lead at a time, with tape over the other.</p>""" + rows(
        (16, BLACK, "Battery black", "Charger B&#8722;", ""), (17, RED, "Battery red", "Charger B+", ""))),
    step(11, "First switch-on", """
<ol><li><b>Switch on, no USB.</b> The greeting shows and nothing gets warm. Nothing at all? Plug USB into the <b>charger</b> for a few
seconds to wake its protection, then try again. Still nothing: check the diode's stripe.</li>
<li><b>Switch off, USB into the charger.</b> Red light means charging, blue means full. Stay with it for the first charge.</li>
<li><b>Switch on, USB into the ESP32.</b> It keeps running and nothing gets warm. Only do this with the 1N5819 fitted.</li>
<li><b>Hold the touch pad 1.5 s, choose Info.</b> The battery voltage should match your meter.</li></ol>
<p class="stop"><b>Anything hot, puffed up or smelling?</b> Switch off, unplug, and move the battery onto a tile or metal tin.</p>"""),
])

CSS = f"""*{{box-sizing:border-box}}
body{{margin:0;background:#fff;color:{INK};font-family:Inter,system-ui,sans-serif}}
.sheet{{width:1500px;padding:44px 46px 40px}}
h1{{font-size:50px;line-height:1.05;margin:0 0 10px;letter-spacing:-.025em}}
.lede{{font-size:23px;line-height:1.4;color:{MUTED};margin:0 0 20px}} .lede b{{color:{INK}}}
svg{{display:block;width:100%;height:auto;font-family:Inter,system-ui,sans-serif}}
.cols{{display:grid;grid-template-columns:1fr 1fr;gap:20px;align-items:start}}
section{{border:2px solid #d9dfe8;border-radius:14px;padding:18px 22px 16px;margin-bottom:20px}}
section.warn{{background:#fff6f4;border-color:#e0584c}}
h2{{font-size:27px;margin:0 0 10px;display:flex;gap:12px;align-items:center;letter-spacing:-.01em}}
h2 span{{background:{INK};color:#fff;border-radius:9px;min-width:40px;height:40px;display:grid;place-items:center;font-size:23px}}
p,li{{font-size:20px;line-height:1.42;margin:0 0 9px}} ul,ol{{margin:0 0 6px;padding-left:24px}}
table{{border-collapse:collapse;width:100%;font-size:21px}} td{{padding:7px 6px;border-bottom:1px solid #e4e8ee}}
td.b{{width:34px}} td.b::before{{content:"";display:block;width:23px;height:23px;border:2.5px solid #98a2b0;border-radius:5px}}
td:nth-child(2){{width:48px}} td:nth-child(3){{width:205px}} td.ar{{width:34px;color:{MUTED}}}
small{{display:block;color:{MUTED};font-size:17px}}
.n{{display:inline-grid;place-items:center;width:36px;height:36px;border-radius:50%;color:#fff;font-style:normal;font-weight:800;font-size:19px}}
.test{{background:#e9f6ee;border-radius:9px;padding:10px 14px;margin:12px 0 0}}
.stop{{background:#fff1ef;border-radius:9px;padding:10px 14px;margin:8px 0 0}}
.chk{{columns:2}} .joints{{margin:2px 0 8px}}
"""


def page(body):
    return f'<!doctype html><html lang="en"><meta charset="utf-8"><title>Bag clip soldering</title><style>{CSS}</style><body>{body}</body></html>'


SHEETS = {
    "final_solder_1_wiring": page(f"""<div class="sheet"><h1>Solder everything: the whole clip</h1>
<p class="lede"><b>Follow the numbers 1 to 17.</b> Both main boards are drawn from the back, the side you solder on.
Sheet 2 has the steps and tests in the same order.</p>{WIRING}</div>"""),
    "final_solder_2_steps": page(f"""<div class="sheet"><h1>Solder everything: the steps</h1>
<p class="lede"><b>Work from step 1 to step 11.</b> The coloured numbers match the picture on sheet 1. Tick each box once the joint is soldered and tugged.</p>
<div class="cols"><div>{LEFT}</div><div>{RIGHT}</div></div></div>"""),
}

SHOT = """const { chromium } = require('playwright');
(async () => {
  const [out, tmp, ...names] = process.argv.slice(2);
  const b = await chromium.launch();
  for (const n of names) {
    const p = await b.newPage({ viewport: { width: 1500, height: 1000 }, deviceScaleFactor: 2 });
    await p.goto('file://' + tmp + '/' + n + '.html');
    await p.evaluate(() => document.fonts.ready);
    await p.screenshot({ path: out + '/' + n + '.png', fullPage: true });
  }
  // the PDF is the two pictures, one per A4 page
  const p = await b.newPage();
  await p.goto('file://' + tmp + '/print.html');
  await p.pdf({ path: out + '/final_solder_guide.pdf', format: 'A4', printBackground: true });
  await b.close();
})();"""

with tempfile.TemporaryDirectory() as tmp:
    for name, html in SHEETS.items():
        with open(f"{tmp}/{name}.html", "w") as f:
            f.write(html)
    with open(tmp + "/print.html", "w") as f:
        f.write("<!doctype html><style>@page{size:A4;margin:0}body{margin:0}img{display:block;width:210mm;height:296mm;"
                "object-fit:contain;break-after:page}img:last-child{break-after:auto}</style>"
                + "".join(f'<img src="file://{OUT}/{name}.png">' for name in SHEETS))
    with open(tmp + "/shot.js", "w") as f:
        f.write(SHOT)
    subprocess.run(["node", tmp + "/shot.js", OUT, tmp, *SHEETS], check=True)
print("written to", OUT)
