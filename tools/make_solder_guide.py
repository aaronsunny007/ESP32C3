#!/usr/bin/env python3
"""Draw the two soldering reference sheets (docs/images/soldering_*.png).

    python3 tools/make_solder_guide.py [outdir]

Writes page1.html and page2.html, then renders them to PNG with Playwright if
it is installed (node + playwright). Without it you still get the HTML, which
any browser will print to paper or PDF at 1500 px wide.
"""
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../docs/images"
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------- SVG pieces
# Shared SVG snippets for the soldering sheet. Pure strings, no deps.

def board(x, y, w=260, h=26):
    """PCB slab, side view."""
    return f'''<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="2" fill="#2f6b4f"/>
<rect x="{x}" y="{y}" width="{w}" height="4" fill="#3f8a66"/>'''

def pad(cx, y, w=54, h=5):
    """Copper pad on the top face of the board."""
    return f'<rect x="{cx-w/2}" y="{y-h}" width="{w}" height="{h}" rx="1.5" fill="#c8862a"/>'

def hole_pin(cx, y_top, y_bot, w=9):
    """Header pin going down through the hole."""
    return f'''<rect x="{cx-w/2}" y="{y_top}" width="{w}" height="{y_bot-y_top}" fill="#8c8f96"/>
<rect x="{cx-w/2}" y="{y_top}" width="3" height="{y_bot-y_top}" fill="#b9bcc3"/>'''

def fillet_good(cx, y, h=30, half=26):
    """The cone we want: solder climbs the pin and wets right out to the pad edge."""
    return (f'<path d="M {cx-half} {y} '
            f'C {cx-half*0.55} {y} {cx-7} {y-h*0.72} {cx-5} {y-h} '
            f'L {cx+5} {y-h} '
            f'C {cx+7} {y-h*0.72} {cx+half*0.55} {y} {cx+half} {y} Z" '
            f'fill="#aeb3bd" stroke="#6f747d" stroke-width="1.5"/>')

def fillet_starved(cx, y, h=12, half=11):
    """Too little solder: a thin ring, pad not covered."""
    return (f'<path d="M {cx-half} {y} C {cx-8} {y} {cx-6} {y-h} {cx-5} {y-h} '
            f'L {cx+5} {y-h} C {cx+6} {y-h} {cx+8} {y} {cx+half} {y} Z" '
            f'fill="#aeb3bd" stroke="#6f747d" stroke-width="1.5"/>')

def fillet_blob(cx, y, r=21):
    """Cold joint: a ball sitting on top, not wetted to anything."""
    return (f'<circle cx="{cx}" cy="{y-r*0.80}" r="{r}" fill="#aeb3bd" stroke="#6f747d" stroke-width="1.5"/>'
            f'<path d="M {cx-7} {y} L {cx+7} {y} L {cx+5} {y-6} L {cx-5} {y-6} Z" fill="#8c8f96"/>')

def iron(x, y, angle=-42, scale=1.0, label=True):
    """Soldering iron, tip at (x, y), coming in from the upper right."""
    lab = (f'<text x="46" y="-40" font-size="15" fill="#444" '
           f'transform="rotate({-angle})">iron</text>') if label else ''
    return f'''<g transform="translate({x},{y}) rotate({angle}) scale({scale})">
  <path d="M 0 0 L 16 -7 L 16 7 Z" fill="#7a7f87"/>
  <rect x="14" y="-7" width="34" height="14" fill="#9aa0a8"/>
  <rect x="46" y="-10" width="22" height="20" rx="3" fill="#55595f"/>
  <rect x="66" y="-13" width="76" height="26" rx="8" fill="#1f6fb8"/>
  <rect x="66" y="-13" width="76" height="8" rx="4" fill="#3d8bd4"/>
  {lab}
</g>'''

def solder_wire(x, y, length=110, label=True, lx=-96, ly=-16):
    """Solder wire coming in from the UPPER LEFT, tip at (x, y)."""
    ang = 212                      # up and to the left
    lab = (f'<text x="{x+lx}" y="{y+ly}" font-size="15" fill="#444">solder</text>') if label else ''
    return f'''<g><g transform="translate({x},{y}) rotate({ang})">
  <rect x="0" y="-3" width="{length}" height="6" rx="3" fill="#cfd4dc"/>
  <rect x="0" y="-3" width="{length}" height="2" rx="1" fill="#eef1f5"/>
</g>{lab}</g>'''

def tick(x, y, s=1.0):
    return (f'<g transform="translate({x},{y}) scale({s})"><circle cx="0" cy="0" r="17" fill="#1b8a4b"/>'
            f'<path d="M -8 0 L -2.5 6 L 8.5 -6" stroke="#fff" stroke-width="4" fill="none" '
            f'stroke-linecap="round" stroke-linejoin="round"/></g>')

def cross(x, y, s=1.0):
    return (f'<g transform="translate({x},{y}) scale({s})"><circle cx="0" cy="0" r="17" fill="#c23934"/>'
            f'<path d="M -7 -7 L 7 7 M 7 -7 L -7 7" stroke="#fff" stroke-width="4" '
            f'stroke-linecap="round"/></g>')

def arrow(x1, y1, x2, y2, color="#c23934", w=3):
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="{w}" '
            f'marker-end="url(#ah)"/>')


HEAD = '''<!doctype html><html><head><meta charset="utf-8"><style>
*{box-sizing:border-box;margin:0;padding:0}
body{width:1500px;background:#fff;font-family:"DejaVu Sans",Arial,sans-serif;color:#1a1d21;padding:44px 48px 54px}
h1{font-size:40px;letter-spacing:-.5px}
h1 small{display:block;font-size:19px;font-weight:400;color:#5c6268;margin-top:9px;letter-spacing:0}
h2{font-size:25px;margin:40px 0 4px;padding-top:22px;border-top:3px solid #1a1d21}
h2 span{color:#1f6fb8}
.sub{font-size:17px;color:#5c6268;margin-bottom:20px}
.row{display:flex;gap:18px;align-items:flex-start}
.fig{flex:1;border:2px solid #d8dce1;border-radius:11px;padding:14px 15px 16px;background:#fcfcfd}
.fig.ok{border-color:#1b8a4b;background:#f3faf5}
.fig.no{border-color:#c23934;background:#fdf4f3}
.n{display:inline-block;width:29px;height:29px;line-height:29px;text-align:center;background:#1a1d21;
   color:#fff;border-radius:50%;font-size:17px;font-weight:700;margin-right:9px;vertical-align:-3px}
.t{font-size:20px;font-weight:700;display:inline}
.c{font-size:16.5px;line-height:1.5;color:#33383d;margin-top:11px}
.c b{color:#1a1d21}
.count{font-size:15px;font-weight:700;color:#1f6fb8;margin-top:7px}
.verdict{font-size:19px;font-weight:700;margin-top:10px}
.ok .verdict{color:#1b8a4b} .no .verdict{color:#c23934}
ul{margin:8px 0 0 21px} li{font-size:16.5px;line-height:1.62;margin-bottom:5px}
.rules{background:#1a1d21;color:#fff;border-radius:12px;padding:22px 26px;margin-top:16px}
.rules h3{font-size:21px;margin-bottom:11px}
.rules li{color:#e8eaec;margin-bottom:7px}
.rules b{color:#ffd166}
.warn{border-left:5px solid #c23934;background:#fdf4f3;padding:13px 17px;margin-top:15px;
      font-size:16.5px;line-height:1.52;border-radius:0 8px 8px 0}
.foot{margin-top:34px;font-size:14.5px;color:#7c8288;border-top:1px solid #d8dce1;padding-top:13px}
svg{display:block;margin:0 auto}
</style></head><body>
<svg width="0" height="0"><defs>
<marker id="ah" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto">
<path d="M 0 0 L 10 5 L 0 10 z" fill="#c23934"/></marker>
<marker id="ahb" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto">
<path d="M 0 0 L 10 5 L 0 10 z" fill="#1f6fb8"/></marker>
</defs></svg>
<h1>Soldering, one joint at a time
<small>ESP32-C3 bag clip &middot; stick the four steps, and every joint on this build is the same joint</small></h1>
'''

def svg(w, h, body):
    return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{body}</svg>'

# ---------------------------------------------------------------- the four steps
BY = 150          # board top edge
PINTOP = 86
CX = 130
def base(extra=""):
    return (board(0, BY, 260, 26) + pad(CX, BY) +
            hole_pin(CX, PINTOP, BY + 26) + extra)

s1 = base(iron(CX + 20, BY - 6, label=False) +
          '<text x="8" y="112" font-size="15" font-weight="700" fill="#1f6fb8">touches BOTH</text>' +
          f'<line x1="44" y1="120" x2="{CX-12}" y2="{BY-16}" stroke="#1f6fb8" stroke-width="2.5" marker-end="url(#ahb)"/>' +
          f'<line x1="78" y1="120" x2="{CX+12}" y2="{BY-5}" stroke="#1f6fb8" stroke-width="2.5" marker-end="url(#ahb)"/>' +
          '<text x="196" y="38" font-size="15" fill="#444">iron</text>')

s2 = base(iron(CX + 20, BY - 6, label=False) + fillet_good(CX, BY - 5, 22, 20) +
          solder_wire(CX - 12, BY - 12, 104, True, -92, -30))

s3 = base(iron(CX + 20, BY - 6, label=False) + fillet_good(CX, BY - 5) +
          solder_wire(CX - 52, BY - 46, 86, True, -74, -22) +
          arrow(CX - 34, BY - 30, CX - 66, BY - 58))

s4 = base(fillet_good(CX, BY - 5) + iron(CX + 86, BY - 70, -42, 1.0, False) +
          arrow(CX + 30, BY - 22, CX + 68, BY - 56) + tick(34, 40))

steps = [
 ("Heat pad and pin", s1,
  "Lay the <b>side</b> of the tip so it touches the copper ring <b>and</b> the pin at the same time. Not the tip&rsquo;s point. Both must get hot or the solder sticks to only one.",
  "count 1 &middot; 2"),
 ("Feed the solder in", s2,
  "Touch the solder wire to the <b>far side of the joint</b>, where pad meets pin &mdash; never onto the iron. It melts and runs <b>towards</b> the heat, filling the ring by itself.",
  "count 1 &middot; 2"),
 ("Solder away first", s3,
  "Pull the <b>wire</b> out while the iron stays put. Half a second. This is the step everyone skips, and it&rsquo;s what makes a blob instead of a cone.",
  "half a second"),
 ("Then the iron", s4,
  "Lift the iron straight up and away. <b>Don&rsquo;t move the board</b> for about 3 seconds while it sets. It goes from shiny-wet to solid matt-shiny.",
  "then hold still, 3"),
]
rows = "".join(
  f'<div class="fig"><span class="n">{i}</span><span class="t">{t}</span>'
  f'{svg(260, 200, g)}<div class="c">{c}</div><div class="count">{k}</div></div>'
  for i, (t, g, c, k) in enumerate(steps, 1))

HEAD += ('<h2>The four steps &mdash; <span>every joint, in this order</span></h2>'
 '<p class="sub">Side view, cut through one hole. The whole thing takes about 4 seconds. '
 'If you are past 5 seconds, stop, let it cool, and start again &mdash; long heat lifts the pad off the board.</p>'
 f'<div class="row">{rows}</div>')

# ---------------------------------------------------------------- good vs bad
def judged(fill, with_bridge=False):
    if with_bridge:
        g = (board(0, BY, 260, 26) + pad(CX - 34, BY) + pad(CX + 34, BY) +
             hole_pin(CX - 34, PINTOP, BY + 26) + hole_pin(CX + 34, PINTOP, BY + 26) +
             fillet_good(CX - 34, BY - 5, 26, 22) + fillet_good(CX + 34, BY - 5, 26, 22) +
             f'<path d="M {CX-34} {BY-20} Q {CX} {BY-36} {CX+34} {BY-20} '
             f'Q {CX} {BY-13} {CX-34} {BY-20} Z" fill="#aeb3bd" stroke="#6f747d" stroke-width="1.5"/>')
        return g
    return board(0, BY, 260, 26) + pad(CX, BY) + hole_pin(CX, PINTOP, BY + 26) + fill

cases = [
 ("ok", "A cone, or a tiny volcano", judged(fillet_good(CX, BY - 5)) + tick(216, 46),
  "Solder has <b>wetted out</b> to the edge of the copper ring and climbed a little way up the pin. Slightly shiny. Concave sides.", "This is the one"),
 ("no", "Starved", judged(fillet_starved(CX, BY - 5)) + cross(216, 46),
  "A thin collar, bare copper still showing around it. Holds for a week, then fails when the clip gets knocked. <b>Add a touch more solder.</b>", "Not enough solder"),
 ("no", "Ball on top", judged(fillet_blob(CX, BY)) + cross(216, 46),
  "Dull and round, sitting on the pad like a water drop instead of spreading. The pad never got hot. <b>Reheat until it slumps flat.</b>", "Cold joint"),
 ("no", "Two pads joined", judged(None, True) + cross(216, 46),
  "Solder bridging to the neighbour. On a 2.54&nbsp;mm header this is easy to do and <b>can short 3.3&nbsp;V to a pin.</b> Wipe the tip clean, then drag it across the gap to pull the excess off.", "Bridge &mdash; fix before power"),
]
rows = "".join(
  f'<div class="fig {k}"><span class="t">{t}</span>{svg(260, 200, g)}'
  f'<div class="c">{c}</div><div class="verdict">{v}</div></div>'
  for k, t, g, c, v in cases)
HEAD += ('<h2>What a finished joint should look like &mdash; <span>check every one</span></h2>'
 '<p class="sub">Look from the side, not straight down. Shape tells you more than shine does.</p>'
 f'<div class="row">{rows}</div>')
open(OUT + "/page1.html", "w").write(HEAD + "</body></html>")
print("page1 written")


STYLE = open(OUT + "/page1.html").read().split("<svg width=\"0\"")[0].split("<style>")[1].split("</style>")[0]

HEAD = f'''<!doctype html><html><head><meta charset="utf-8"><style>{STYLE}
.wide{{border:2px solid #d8dce1;border-radius:11px;padding:16px 19px 18px;background:#fcfcfd;flex:1}}
.wide .t{{font-size:21px}}
.lbl{{font-size:15px;fill:#33383d}}
</style></head><body>
<svg width="0" height="0"><defs>
<marker id="ah" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto">
<path d="M 0 0 L 10 5 L 0 10 z" fill="#c23934"/></marker>
<marker id="ahb" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto">
<path d="M 0 0 L 10 5 L 0 10 z" fill="#1f6fb8"/></marker>
</defs></svg>
<h1>The two jobs on this build
<small>ESP32-C3 bag clip &middot; 16 header pins, then 4 OLED wires &middot; same four steps for all of them</small></h1>
'''
def svg(w, h, b): return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'

# ---------------- header, side view: which way round
g = []
BY, W = 132, 420
g.append(board(60, BY, 300, 24))
# plastic spacer under the board
g.append(f'<rect x="78" y="{BY+24}" width="264" height="22" fill="#2b2f35"/>')
for i in range(8):
    cx = 96 + i * 36
    g.append(pad(cx, BY))
    g.append(hole_pin(cx, BY - 11, BY + 24))          # short tip poking up through the hole
    g.append(f'<rect x="{cx-4.5}" y="{BY+46}" width="9" height="62" fill="#8c8f96"/>')  # long pin down
    g.append(f'<rect x="{cx-4.5}" y="{BY+46}" width="3" height="62" fill="#b9bcc3"/>')
    g.append(fillet_good(cx, BY - 5, 22, 15))
g.append(f'<text x="210" y="{BY+132}" font-size="15" font-weight="700" fill="#1a1d21" text-anchor="middle">long pins point DOWN, into the breadboard</text>')
g.append('<text x="60" y="30" font-size="16" font-weight="700" fill="#1b8a4b">solder on THIS face (the top)</text>')
g.append(f'<line x1="150" y1="38" x2="132" y2="{BY-18}" stroke="#1b8a4b" stroke-width="2.5" marker-end="url(#ahb)"/>')
g.append(f'<text x="210" y="{BY+18}" font-size="13" fill="#eaf3ee" text-anchor="middle">ESP32 board (edge-on)</text>')
g.append(f'<text x="210" y="{BY+40}" font-size="12.5" fill="#e8eaec" text-anchor="middle">black plastic strip, UNDER the board</text>')
hdr_side = "".join(g)

# ---------------- header, top view: tacking order
g = []
g.append('<rect x="40" y="36" width="340" height="150" rx="6" fill="#2f6b4f"/>')
g.append('<rect x="40" y="36" width="340" height="150" rx="6" fill="none" stroke="#20503a" stroke-width="2"/>')
g.append('<rect x="150" y="26" width="120" height="16" rx="4" fill="#3a3f46"/>')
g.append('<text x="210" y="20" font-size="14" fill="#5c6268" text-anchor="middle">USB-C</text>')
order = {0: "1st", 7: "2nd"}
for i in range(8):
    for side, x in (("L", 64), ("R", 356)):
        y = 58 + i * 17.4
        g.append(f'<circle cx="{x}" cy="{y}" r="6.5" fill="#c8862a"/>')
        g.append(f'<circle cx="{x}" cy="{y}" r="2.6" fill="#1a1d21"/>')
    if i in order:
        y = 58 + i * 17.4
        g.append(f'<circle cx="64" cy="{y}" r="12" fill="none" stroke="#c23934" stroke-width="3"/>')
        g.append(f'<text x="22" y="{y+5}" font-size="14" font-weight="700" fill="#c23934" text-anchor="middle">{order[i]}</text>')
g.append('<text x="210" y="118" font-size="15" fill="#e8eaec" text-anchor="middle">solder those two,</text>')
g.append('<text x="210" y="138" font-size="15" fill="#e8eaec" text-anchor="middle">check it sits square,</text>')
g.append('<text x="210" y="158" font-size="15" fill="#e8eaec" text-anchor="middle">then do the other 14</text>')
hdr_top = "".join(g)

HEAD += ('<h2>Job 1 &mdash; <span>the 16 header pins on the ESP32</span></h2>'
 '<p class="sub">The pins come loose in the bag. Get them in straight and the board will sit flat in the breadboard for good.</p>'
 '<div class="row">'
 f'<div class="wide"><span class="t">Which way round</span>{svg(420, 300, hdr_side)}'
 '<div class="c">Push the <b>short</b> pins up through the holes from underneath, so the black strip ends up <b>under</b> the board and the long pins point down. '
 'You solder the short tips on the <b>top</b> face. Get this backwards and the board won&rsquo;t reach the breadboard.</div></div>'
 f'<div class="wide"><span class="t">Order to solder them</span>{svg(420, 300, hdr_top)}'
 '<div class="c">Sit the board on the breadboard with the pins in it &mdash; the breadboard holds everything square while you work, and that is the whole trick. '
 'Solder <b>one corner pin</b>, then the <b>far corner</b>, then look from the side. Crooked? Reheat that one pin and nudge it. '
 'Once it is square, do the remaining 14 in any order.</div></div>'
 '<div class="wide"><span class="t">While you go</span>'
 '<ul>'
 '<li><b>Wipe the tip</b> on the damp sponge every few joints. A black crusty tip stops passing heat and nothing will stick.</li>'
 '<li><b>Keep the tip wet</b> with a little solder when you put it down. That is &ldquo;tinning&rdquo;, and it keeps the tip alive.</li>'
 '<li>Work down one side, then the other. The board gets warm &mdash; that is fine and normal.</li>'
 '<li>Pins 1&ndash;8 on the left are <b>5V, G, 3.3, 4, 3, 2, 1, 0</b>. Nothing to do differently, but it is worth knowing which is which while you can still see them.</li>'
 '<li>When all 16 are done, look along the row <b>from the end</b>, at eye level. Any two cones touching is a bridge &mdash; fix it now, not after power.</li>'
 '</ul></div>'
 '</div>')

# ---------------- OLED wires
g = []
g.append('<rect x="30" y="54" width="150" height="110" rx="5" fill="#16325c"/>')
g.append('<rect x="44" y="66" width="122" height="62" rx="3" fill="#0a1526"/>')
g.append('<text x="105" y="104" font-size="15" fill="#6fa8e8" text-anchor="middle">1.3&quot; screen</text>')
names = ["VCC", "GND", "SCK", "SDA"]
cols = ["#c23934", "#1a1d21", "#d9a520", "#1f8a4b"]
for i, (n, c) in enumerate(zip(names, cols)):
    y = 150
    x = 50 + i * 33
    g.append(f'<circle cx="{x}" cy="{y}" r="7.5" fill="#c8862a"/><circle cx="{x}" cy="{y}" r="3" fill="#0a1526"/>')
    g.append(f'<text x="{x}" y="{y+24}" font-size="12.5" fill="#1a1d21" text-anchor="middle">{n}</text>')
    # wire leaving to the right
    g.append(f'<path d="M {x} {y} C {x+40} {y} 250 {96+i*20} 300 {96+i*20}" stroke="{c}" '
             f'stroke-width="6" fill="none" stroke-linecap="round"/>')
    g.append(fillet_good(x, y - 7, 15, 10))
g.append('<rect x="298" y="78" width="38" height="92" rx="5" fill="#3a3f46"/>')
g.append('<text x="317" y="190" font-size="13" fill="#33383d" text-anchor="middle">heat-shrink</text>')
g.append('<text x="356" y="70" font-size="15" font-weight="700" fill="#1f6fb8" text-anchor="end">to the breadboard</text>')
oled = "".join(g)

HEAD += ('<h2>Job 2 &mdash; <span>the four wires on the 1.3&quot; screen</span></h2>'
 '<p class="sub">Your screen came with no header soldered on. Four joints. These are easier than the header pins, '
 'because there is nothing next door to bridge to.</p>'
 '<div class="row">'
 f'<div class="wide"><span class="t">Wires straight into the pads</span>{svg(360, 210, oled)}'
 '<div class="c">Strip about 4&nbsp;mm, twist the strands, and <b>tin the wire end first</b> &mdash; melt a little solder into it until it goes silver and stiff. '
 'Then poke it through the hole, bend it over, and do the four steps. A tinned wire goes in on the first try; a frayed one fights you.'
 '<br><br><b>Match your own board&rsquo;s printing</b>, not this drawing. Yours reads <b>VCC, GND, SCK, SDA</b>, '
 'which is a different order from the 0.96&quot; board in the guide. Wire it by the labels: VCC&rarr;3.3, GND&rarr;G, SCK&rarr;GPIO&nbsp;9, SDA&rarr;GPIO&nbsp;8.</div></div>'
 '<div class="wide"><span class="t">Or solder a 4-pin header instead</span>'
 '<ul>'
 '<li>If you would rather keep it swappable, solder a 4-pin bit of header into the screen and use female-to-male jumpers. '
 'Same four steps, and the breadboard holds it square, exactly like the ESP32.</li>'
 '<li><b>Wires direct is better for the finished clip</b> &mdash; a header adds about 9&nbsp;mm of height and the panda case is tight.</li>'
 '<li>Leave the wires long for now (10&ndash;15&nbsp;cm). You can always shorten them at assembly; you cannot lengthen them.</li>'
 '<li>Slide the heat-shrink on <b>before</b> you solder the other end. Everyone forgets this once.</li>'
 '</ul>'
 '<div class="warn"><b>Do the screen last.</b> It is the one part you have already proved works. '
 'Get the 16 header pins done, bench-test the board again, and only then commit the screen&rsquo;s wires.</div>'
 '</div>'
 '</div>')

HEAD += ('<div class="rules"><h3>The five that actually matter</h3><ul>'
 '<li><b>Heat the metal, not the solder.</b> Solder flows towards heat. If you melt it on the iron and wipe it on, it will not stick &mdash; that is the single most common beginner mistake.</li>'
 '<li><b>4 seconds on, then off.</b> Past 5 seconds you start cooking the board and can lift the copper pad clean off. If it is not taking, stop, let it cool, wipe the tip, try again.</li>'
 '<li><b>Solder away first, iron away second.</b> This is what gives a cone instead of a ball.</li>'
 '<li><b>Don&rsquo;t breathe the smoke, and wash your hands after.</b> That smoke is flux, not lead, but open a window anyway. '
 'If your kit&rsquo;s solder is leaded, the handwashing is not optional.</li>'
 '<li><b>Nothing is powered while you solder.</b> No USB, no battery &mdash; especially not the LiPo. Unplug everything first.</li>'
 '</ul></div>')

HEAD += ('<div class="warn"><b>If a joint simply will not take:</b> it is almost never your technique. '
 'It is a dirty tip (wipe it), a tip that is not tinned (melt fresh solder onto it), '
 'or an iron that has not finished heating (give a cheap kit a full 3&ndash;4 minutes). '
 'Check those three before you decide you are bad at this.</div>')

HEAD += ('<div class="foot">Practice first: solder 3 or 4 pins onto a spare bit of header, or the leads of one of the spare resistors, '
 'before you touch the ESP32. Ten minutes of practice is the difference, and the resistors cost 2 rupees.</div>')
open(OUT + "/page2.html", "w").write(HEAD + "</body></html>")
print("page2 written")


# ---------------------------------------------------------------- render
SHOT = """const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch();
  for (const [src, out] of process.argv.slice(2).map(s => s.split('=>'))) {
    const p = await b.newPage({ viewport: { width: 1500, height: 1200 }, deviceScaleFactor: 2 });
    await p.goto('file://' + src);
    await p.waitForTimeout(400);
    await p.screenshot({ path: out, fullPage: true });
    await p.close();
  }
  await b.close();
})();"""

js = OUT + "/_shot.js"
open(js, "w").write(SHOT)
pairs = [f"{OUT}/page1.html=>{OUT}/soldering_1_steps.png",
         f"{OUT}/page2.html=>{OUT}/soldering_2_jobs.png"]
try:
    subprocess.run(["node", js, *pairs], check=True)
    print("PNGs written to", OUT)
except (OSError, subprocess.CalledProcessError) as e:
    print("No Playwright render (%s). The HTML is in %s" % (e, OUT))
finally:
    os.remove(js)
