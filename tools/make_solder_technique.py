#!/usr/bin/env python3
"""Draw the wire-soldering how-to sheet (docs/images/soldering_4_technique.png).

    python3 tools/make_solder_technique.py [outdir]

What to use, which way each wire lies, where the iron and the solder go, and the
order of steps for the seven wires. Method matches tools/make_solder_guide.py
(heat both, feed on the far side, solder away first, 4 seconds).
Writes page4.html and renders it to PNG with Playwright if node is available.
"""
import math
import os
import subprocess
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../docs/images"
OUT = os.path.abspath(OUT)
os.makedirs(OUT, exist_ok=True)

INK = "#15181d"
MUTED = "#5b6472"
COPPER = "#c8862a"
BOARD = "#2f6b4f"
BOARD_TOP = "#3f8a66"
SOLDER = "#aeb3bd"
SOLDER_D = "#6f747d"
WIRE = "#d7372b"
BLUE = "#1f5fb8"
GOOD = "#1b8a4b"


# ------------------------------------------------------------------ pieces
def T(x, y, s, size=16, fill=INK, weight=600, anchor="start"):
    """Label with a white halo so wires never wash it out."""
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}" stroke="#fff" stroke-width="5" paint-order="stroke">{s}</text>')


def board(x, y, w, h=26):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="2" fill="{BOARD}"/>'
            f'<rect x="{x}" y="{y}" width="{w}" height="4" fill="{BOARD_TOP}"/>')


def pad(x, y, w, h=5):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.5" fill="{COPPER}"/>'


def wire(d, col=WIRE, w=6):
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def solder_rod(x1, y1, x2, y2):
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#cfd4dc" stroke-width="7" stroke-linecap="round"/>'
            f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#eef1f5" stroke-width="2" stroke-linecap="round"/>')


def arrow(x1, y1, x2, y2, col=BLUE):
    a = math.atan2(y2 - y1, x2 - x1)
    L, s = 13, 0.42
    p1 = (x2 - L * math.cos(a - s), y2 - L * math.sin(a - s))
    p2 = (x2 - L * math.cos(a + s), y2 - L * math.sin(a + s))
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{col}" stroke-width="3" stroke-linecap="round"/>'
            f'<polygon points="{x2:.1f},{y2:.1f} {p1[0]:.1f},{p1[1]:.1f} {p2[0]:.1f},{p2[1]:.1f}" fill="{col}"/>')


def iron(x, y, angle, scale=0.9):
    """Iron with its tip at (x, y). angle = the way the body points, SVG degrees (-45 is up-right)."""
    return (f'<g transform="translate({x},{y}) rotate({angle}) scale({scale})">'
            '<path d="M 0 0 L 16 -7 L 16 7 Z" fill="#7a7f87"/>'
            '<rect x="14" y="-7" width="34" height="14" fill="#9aa0a8"/>'
            '<rect x="46" y="-10" width="22" height="20" rx="3" fill="#55595f"/>'
            '<rect x="66" y="-13" width="76" height="26" rx="8" fill="#1f6fb8"/>'
            '<rect x="66" y="-13" width="76" height="8" rx="4" fill="#3d8bd4"/></g>')


def svg(body, w=460, h=250, label="diagram"):
    return f'<svg viewBox="0 0 {w} {h}" role="img" aria-label="{label}">{body}</svg>'


# ------------------------------------------------------------------ panels
# 1. wire through a hole (OLED pads): side view
through = svg(
    board(40, 100, 380)
    + '<rect x="198" y="100" width="14" height="26" fill="#0d1117"/>'
    + pad(178, 126, 54)
    + f'<polygon points="180,131 230,131 218,146 192,146" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'
    + wire("M 205 38 L 205 142 L 282 142")
    + T(40, 24, "1  push the wire down through the hole, from the front", 15)
    + T(292, 150, "2  bend it over", 15)
    + T(40, 205, "3  solder on the BACK: the cone wets the pad and wire", 15)
    + T(40, 226, "front (top) is not soldered on this kind of pad", 14, MUTED, 500),
    label="Side view: wire pushed through the hole, bent over, soldered on the back")

# 2. wire laid flat on a pad (ESP pin tips, touch pad): side view
flat = svg(
    board(40, 140, 380)
    + pad(160, 135, 150)
    + wire("M 50 131 L 200 131")
    + f'<polygon points="182,135 226,135 218,121 190,121" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'
    + T(40, 40, "1  lay the wire flat across the pad", 15)
    + T(40, 205, "2  solder on top: the cone wets the pad and the wire", 15)
    + T(40, 226, "no hole needed. Same for ESP pins and touch pad.", 14, MUTED, 500),
    label="Side view: wire lying flat on the top of a pad, cone of solder on the joint")

# 3. the joint, side view: iron from the right, solder from the left
side_joint = svg(
    board(30, 160, 400)
    + pad(120, 155, 170)
    + wire("M 40 151 L 190 151")
    + iron(190, 152, -45)
    + solder_rod(96, 118, 180, 146)
    + T(20, 40, "1  iron at about 45°, tip on wire AND pad", 15)
    + T(20, 102, "2  solder from the far side", 15)
    + T(20, 226, "3  solder away first, iron away second", 15)
    + T(20, 246, "hold still for 2 seconds while it sets", 14, MUTED, 500),
    h=260, label="Side view of the joint: iron from the right at 45 degrees, solder fed from the left")

# 4. the joint, top view: iron from top-right, solder from below
top_joint = svg(
    f'<rect x="170" y="70" width="170" height="80" rx="3" fill="{COPPER}"/>'
    + wire("M 40 110 L 200 110")
    + '<ellipse cx="200" cy="110" rx="16" ry="12" fill="#aeb3bd" opacity="0.85"/>'
    + iron(200, 110, -45)
    + solder_rod(252, 206, 204, 118)
    + T(20, 40, "1  iron from the top right", 15)
    + T(20, 150, "wire from the left", 14, MUTED, 500)
    + T(20, 226, "2  solder from below, the far side", 15)
    + T(20, 246, "copper pad shown from above", 14, MUTED, 500),
    h=260, label="Top view: iron from the top right, solder from the bottom, wire from the left")

# 5. what a joint looks like
def joint_good():
    return svg(
        board(0, 84, 160, 18)
        + pad(40, 80, 60, 4)
        + wire("M 8 76 L 70 76", w=5)
        + f'<polygon points="44,80 96,80 84,58 56,58" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'
        ,
        w=160, h=135, label="Good joint: shiny cone climbing the wire onto the pad")


def joint_cold():
    return svg(
        board(0, 84, 160, 18)
        + pad(40, 80, 60, 4)
        + wire("M 8 76 L 70 76", w=5)
        + f'<circle cx="70" cy="66" r="11" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'
        ,
        w=160, h=135, label="Cold joint: dull ball sitting on the pad")


def joint_bridge():
    return svg(
        board(0, 84, 160, 18)
        + pad(20, 80, 40, 4)
        + pad(100, 80, 40, 4)
        + f'<polygon points="50,80 100,80 100,68 75,60 50,68" fill="{SOLDER}" stroke="{SOLDER_D}" stroke-width="1.5"/>'
        ,
        w=160, h=135, label="Bridge: solder joining two neighbouring pads")


JOINTS = "".join(
    f'<figure>{fn()}<figcaption class="{cls}">{cap}</figcaption></figure>'
    for fn, cap, cls in [
        (joint_good, "good: shiny cone", "good"),
        (joint_cold, "cold: dull ball on top", "cold"),
        (joint_bridge, "bridge: two pads joined", "bad")])

KIT = [
    ("Iron, fine tip", "conical or 1 mm chisel. About 320–350 °C; set it to the kit's label. Leaded solder melts lower."),
    ("Solder, 0.8 mm rosin core", "the kit's own solder is fine. If it is leaded, wash your hands after."),
    ("Damp sponge or brass wool", "wipe the tip every few joints. A black crusty tip will not take solder."),
    ("Wire stripper", "strip 4 mm, twist the strands, tin the end."),
    ("Tape or helping hands", "hold the board and the wire still while the joint sets."),
    ("Multimeter on continuity", "the beep proves each wire reaches its pad and nothing else."),
    ("Flux pen (if the kit has none)", "a dab on a pad that balls the solder up."),
    ("Heat-shrink, 4 mm", "slide it onto the wire before you solder the second end."),
]
kit = "".join(f'<li><b>{a}</b><span>{b}</span></li>' for a, b in KIT)

STEPS = [
    ("Warm up and tin the tip", "Let the iron heat 3–4 minutes. Wipe on the sponge, then melt a little solder on the tip until it shines."),
    ("Prepare the wire", "Strip 4 mm, twist the strands, tin the end until it goes silver and stiff. Slide on the heat-shrink."),
    ("Put the wire in place", "On a pad: lay it flat. On the OLED: push it through the hole from the front, bend the end over on the back."),
    ("Tack one joint", "Hold the wire still with tape. Iron on the joint for about a second and add just enough solder to hold it."),
    ("Make the full joint", "Iron at about 45° on the wire and pad together. Count to 2–3, touch solder to the far side. Solder away first, iron away second."),
    ("Never longer than 4–5 seconds", "On the same joint. If it is not taking, stop, let it cool, wipe the tip and start again."),
    ("Check before the next wire", "Shiny cone, a gentle tug, then the multimeter: beep from this pad to the other end, no beep to neighbours. Then the next wire."),
]
steps = "".join(f'<li><span class="n">{i + 1}</span><div><b>{h}</b>{t}</div></li>'
                for i, (h, t) in enumerate(STEPS))

HTML = f"""<!doctype html><meta charset="utf-8">
<title>How to solder the seven wires</title>
<style>
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 24px;max-width:1080px;line-height:1.45}}
 .lede b{{color:{INK}}}
 .row{{display:grid;gap:24px;margin-bottom:24px;align-items:start}}
 .r1{{grid-template-columns:440px 1fr}}
 .r3{{grid-template-columns:1fr 1fr}}
 .panel{{border:2px solid #dfe3ea;border-radius:12px;padding:16px 18px;background:#fcfcfd}}
 h2{{font-size:22px;margin:0 0 12px;letter-spacing:-.01em}}
 .svgs{{display:grid;grid-template-columns:1fr 1fr;gap:14px}}
 .svgs svg,.joints svg{{width:100%;height:auto;display:block;background:#fff;border-radius:8px}}
 .cap{{font-size:14.5px;color:{MUTED};line-height:1.45;margin:10px 0 0}}
 ul{{list-style:none;margin:0;padding:0}}
 .kit li{{padding:9px 0;border-bottom:1px solid #eceff4;font-size:16px;line-height:1.4}}
 .kit b{{display:block;font-size:16.5px}}
 .kit span{{color:#39414e}}
 .steps li{{display:grid;grid-template-columns:34px 1fr;gap:12px;padding:10px 0;border-bottom:1px solid #eceff4}}
 .steps .n{{width:30px;height:30px;border-radius:50%;background:{INK};color:#fff;font-weight:700;
   display:grid;place-items:center;font-size:15px}}
 .steps b{{display:block;font-size:17px;margin-bottom:2px}}
 .steps div{{font-size:16px;line-height:1.45;color:#2b3340}}
 .joints{{display:grid;grid-template-columns:repeat(3,1fr);gap:14px;margin-top:6px}}
 figure{{margin:0}} figcaption{{font-size:18px;font-weight:700;text-align:center;margin-top:8px}}
 .good{{color:{GOOD}}} .cold{{color:#b5651d}} .bad{{color:#c23934}}
 .foot{{margin-top:22px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED};line-height:1.5}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}}
</style>
<body>
<h1>How to solder the seven wires</h1>
<p class="lede"><b>Iron on the joint at about 45°, solder from the far side, solder away first, iron away second, 3&ndash;4 seconds.</b>
Each wire either lies flat on a pad (ESP pins, touch pad) or goes through a hole and bends over on the back (OLED).
Pad positions are the same as the wiring sheet, <code>docs/images/soldering_3_wiring.png</code>.</p>

<div class="row r1">
 <div class="panel"><h2>What to use</h2><ul class="kit">{kit}</ul></div>
 <div class="panel"><h2>Which way the wire lies</h2>
  <div class="svgs">{through}{flat}</div>
  <p class="cap"><b>Holes:</b> the wire goes in from the top and the bend is under the board, so the solder sits on the back. <b>Flat pads:</b> the wire sits on top and the solder goes on top too. Either way the cone climbs the wire.</p>
 </div>
</div>

<div class="row r3">
 <div class="panel"><h2>Where the iron and the solder go</h2>
  <div class="svgs">{side_joint}{top_joint}</div>
  <p class="cap">The iron goes on the side the solder is not coming from. Touch both the wire and the pad with the tip, then bring the solder in from the far side. Never feed solder onto the iron.</p>
 </div>
 <div class="panel"><h2>Order, one wire at a time</h2><ul class="steps">{steps}</ul></div>
</div>

<div class="panel" style="margin-bottom:0"><h2>What a good joint looks like</h2>
 <div class="joints">{JOINTS}</div>
 <p class="cap">Good joints are shiny and smooth, with the solder climbing the wire. A cold joint looks like a dull ball and will fail the first time the clip is bumped. A bridge joins two neighbouring pads, so use the continuity check on every wire.</p>
</div>

<p class="foot">Source: <code>tools/make_solder_technique.py</code>. Regenerate: <code>python3 tools/make_solder_technique.py</code>.
Basics on heat, timing and tip care are in <code>soldering_1_steps.png</code> and <code>soldering_2_jobs.png</code>.</p>
</body>"""

page = OUT + "/page4.html"
open(page, "w").write(HTML)
print("page4 written")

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
js = OUT + "/_shot4.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/soldering_4_technique.png"], check=True)
    print("PNG written to", OUT + "/soldering_4_technique.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
