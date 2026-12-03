#!/usr/bin/env python3
"""Draw the stage 5 battery and power sheet (docs/images/battery_stage5.png).

    python3 tools/make_battery_sheet.py [outdir]

LiPo -> TP4056 -> slide switch -> 1N5819 diode -> ESP32-C3 5V, with the two 100 k
battery-level resistors on GPIO 4 and the ground return. Follows PROJECT.md,
"Wiring: Step B, B2, B3" and the pre-flight checklist, stage 5.
Writes battery_stage5.html and renders it to PNG with Playwright if node is available.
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
BLUE = "#1f5fb8"
BOX_STROKE = "#5b6472"


def T(x, y, s, size=16, fill=INK, weight=600, anchor="start"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}">{s}</text>')


def wire(points, col="#4b5563", w=5):
    d = "M " + " L ".join(f"{x} {y}" for x, y in points)
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def dot(x, y, col=INK, r=6):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{col}"/>'


def svg(body, w=1500, h=500, label="diagram", y0=225):
    return f'<svg viewBox="0 {y0} {w} {h}" role="img" aria-label="{label}">{body}</svg>'


parts = []

# LiPo
parts.append('<rect x="40" y="300" width="170" height="190" rx="12" fill="#e9edf3" stroke="#9aa3b0" stroke-width="2"/>')
parts.append(T(125, 336, "LiPo battery", 18, INK, 700, "middle"))
parts.append(T(125, 362, "450 mAh", 15, MUTED, 500, "middle"))
parts.append(dot(210, 350, RED, 9) + T(192, 334, "+", 20, RED, 700, "middle"))
parts.append(dot(210, 450, BLACK, 9) + T(192, 476, "−", 20, BLACK, 700, "middle"))
parts.append(wire([(210, 350), (330, 350)], RED))
parts.append(wire([(210, 450), (330, 450)], BLACK))

# TP4056 charger
parts.append(f'<rect x="330" y="280" width="250" height="230" rx="10" fill="#f4f6f9" stroke="{BOX_STROKE}" stroke-width="2"/>')
parts.append(T(455, 310, "TP4056 charger", 18, INK, 700, "middle"))
parts.append(T(455, 334, "charges the LiPo from its own Type-C", 13, MUTED, 500, "middle"))
parts.append(T(348, 356, "B+", 15, INK, 700))
parts.append(T(348, 456, "B−", 15, INK, 700))
parts.append(T(562, 356, "OUT+", 15, INK, 700, "end"))
parts.append(T(562, 456, "OUT−", 15, INK, 700, "end"))

# slide switch
parts.append(T(695, 286, "slide switch", 15, INK, 700, "middle"))
parts.append(f'<rect x="640" y="300" width="110" height="100" rx="8" fill="#ffffff" stroke="{BOX_STROKE}" stroke-width="2"/>')
parts.append(dot(640, 350) + dot(750, 322) + dot(750, 378, "#9aa3b0", 6))
parts.append(T(640, 424, "leave empty", 13, MUTED, 500))
parts.append(wire([(580, 350), (640, 350)], "#4b5563"))

# diode: anode on the left, striped cathode on the right
parts.append(wire([(750, 322), (796, 322)], "#4b5563"))
parts.append('<path d="M 796 309 L 796 335 L 822 322 Z" fill="#6b7280"/>')
parts.append(f'<line x1="826" y1="308" x2="826" y2="336" stroke="{INK}" stroke-width="5"/>')
parts.append(T(810, 292, "1N5819", 15, INK, 700, "middle"))
parts.append(wire([(826, 322), (1000, 322)], "#4b5563"))

# battery-level divider: node on the battery side of the diode
parts.append(dot(770, 322, BLUE, 6))
parts.append(wire([(770, 322), (770, 380)], BLUE, 4))
parts.append(f'<rect x="752" y="380" width="36" height="44" fill="#ffffff" stroke="{BLUE}" stroke-width="3"/>')
parts.append(T(800, 408, "R1  100 kΩ", 15, BLUE, 700))
parts.append(wire([(770, 424), (770, 470)], BLUE, 4))
parts.append(dot(770, 470, BLUE, 6))
parts.append(f'<rect x="752" y="490" width="36" height="44" fill="#ffffff" stroke="{BLUE}" stroke-width="3"/>')
parts.append(T(800, 518, "R2  100 kΩ", 15, BLUE, 700))
parts.append(wire([(770, 534), (770, 620)], BLUE, 4))
parts.append(dot(770, 620, INK, 6))
parts.append(wire([(770, 470), (1000, 470)], BLUE, 4))
parts.append(T(880, 458, "to GPIO 4 (battery reading)", 14, BLUE, 700, "middle"))

# ground return
parts.append(wire([(580, 450), (600, 450), (600, 620), (1000, 620)], BLACK, 5))
parts.append(T(640, 642, "common ground", 14, MUTED, 500))

# ESP32-C3
parts.append(T(1000, 246, "ESP32-C3 SuperMini", 18, INK, 700))
parts.append('<rect x="1000" y="260" width="380" height="400" rx="12" fill="#1b2029"/>')
parts.append(dot(1000, 322, "#ffd166", 7) + T(1020, 328, "5V", 17, "#ffd166", 700))
parts.append(dot(1000, 470, "#ffd166", 7) + T(1020, 476, "GPIO 4", 17, "#ffd166", 700))
parts.append(dot(1000, 620, "#ffd166", 7) + T(1020, 626, "GND", 17, "#ffd166", 700))
parts.append('<rect x="1240" y="290" width="40" height="14" rx="3" fill="#d7372b" stroke="#ffffff" stroke-width="2"/>')
parts.append(T(1260, 330, "power LED: remove", 14, "#ffd9d9", 700, "middle"))
parts.append(T(1000, 700, "USB-C also feeds 5V; the diode stops it reaching the battery.", 15, MUTED, 500))

DIAGRAM = svg("\n".join(parts), label="Battery wiring: LiPo to TP4056, switch, diode and 5V, with the battery-level divider on GPIO 4")

SOLDER = [
    ("LiPo red (+) to TP4056 B+", "Tin the wire first and keep the iron on the tab for as little time as you can."),
    ("LiPo black (−) to TP4056 B−", ""),
    ("TP4056 OUT+ to switch centre pin", ""),
    ("Switch outer pin to diode anode", "The anode is the end without the stripe."),
    ("Diode cathode (striped end) to ESP 5V", "Heat-shrink over the diode when you're done."),
    ("TP4056 OUT− to ESP GND", ""),
    ("R1 between the switch outer pin and GPIO 4", "The same pad as the diode anode."),
    ("R2 between GPIO 4 and GND", "Never connect the battery straight to GPIO 4."),
    ("Remove the red power LED", "Step B3 in PROJECT.md. It draws about 1 mA even in deep sleep."),
]
solder = "".join(
    f'<li><b>{h}</b>{("<span>" + t + "</span>") if t else ""}</li>' for h, t in SOLDER)

TESTS = [
    ("Before any power", "Battery unplugged, switch OFF. Beep-test neighbouring pins: no steady beep. The capacitor chirp that stops is fine."),
    ("Battery in, switch OFF", "Nothing should be warm and the clip is dark."),
    ("Switch ON, no USB", "Measure ESP 5V: about 0.3 V below the battery (roughly 3.9 V on a full cell). The clip should boot."),
    ("Battery icon", "Set BATT_FITTED 1 in config.h, flash, and check the Info screen (hold the pad, choose Info)."),
    ("Calibrate", "Compare Batt x.xx V with a multimeter on the battery. Set BATT_CAL to real ÷ shown."),
    ("USB into the TP4056", "Its LED is red while charging and blue when full."),
    ("USB into the ESP, switch ON", "The clip keeps running and nothing gets warm. The diode is doing its job."),
    ("Sleep current", "Multimeter in series with the switch. Asleep it should be well under 1 mA."),
]
tests = "".join(f'<li><b>{h}</b><span>{t}</span></li>' for h, t in TESTS)

HTML = f"""<!doctype html><meta charset="utf-8">
<title>Stage 5: battery and power</title>
<style>
 *{{box-sizing:border-box}}
 body{{margin:0;padding:38px 44px 46px;width:1500px;background:#fff;
   font-family:'IBM Plex Sans',system-ui,sans-serif;color:{INK}}}
 h1{{font-size:40px;line-height:1.05;margin:0 0 8px;letter-spacing:-.02em}}
 .lede{{font-size:18px;color:{MUTED};margin:0 0 20px;max-width:1080px;line-height:1.45}}
 .lede b{{color:{INK}}}
 svg{{width:100%;height:auto;display:block;margin:0 0 10px}}
 .grid{{display:grid;grid-template-columns:1fr 1fr 1fr;gap:30px;align-items:start;margin-top:12px}}
 h2{{font-size:22px;margin:0 0 10px;letter-spacing:-.01em}}
 ul{{list-style:none;margin:0;padding:0}}
 li{{font-size:16.5px;line-height:1.45;padding:9px 0;border-bottom:1px solid #eceff4}}
 li b{{display:block;font-size:16.5px}}
 li span{{color:#39414e;font-size:15.5px}}
 .warn{{border-left:5px solid {RED};background:#fdf4f3;padding:12px 16px;margin-top:18px;font-size:15.5px;line-height:1.5;border-radius:6px}}
 code{{font-family:'IBM Plex Mono',monospace;font-size:.92em;background:#f1f3f7;padding:1px 5px;border-radius:4px}}
 .foot{{margin-top:24px;padding-top:14px;border-top:2px solid {INK};font-size:14px;color:{MUTED};line-height:1.5}}
</style>
<body>
<h1>Stage 5: battery and power</h1>
<p class="lede"><b>Battery stays off the 3.3 V pin and off GPIO 4.</b> The LiPo runs through the TP4056 and the slide switch, then the diode feeds ESP 5V.
The two 100 k&Omega; resistors read half the battery voltage on GPIO 4. Do all the soldering with the switch OFF and USB unplugged.</p>
{DIAGRAM}
<div class="grid">
 <div>
  <h2>Solder order (about 10 joints)</h2>
  <ul>{solder}</ul>
 </div>
 <div>
  <h2>Test in this order</h2>
  <ul>{tests}</ul>
 </div>
 <div>
  <h2>Rules that stop damage</h2>
  <ul>
   <li><b>Battery to 5V only.</b><span>Never to 3.3 V: a full LiPo is 4.2 V.</span></li>
   <li><b>Never the battery to GPIO 4.</b><span>4.2 V on a GPIO pin will damage the chip. The resistors always go in between.</span></li>
   <li><b>Charge only through the TP4056's own socket.</b><span>Never plug the charger into the ESP to charge the battery.</span></li>
   <li><b>Never short the cell.</b><span>Tape the battery as soon as it is wired, and keep heat-shrink on every joint.</span></li>
   <li><b>Switch OFF for storage.</b><span>The clip still draws a little even asleep.</span></li>
  </ul>
 </div>
</div>
<div class="warn"><b>Battery low warning:</b> below about 3.5 V on the battery the clip shows "Battery low" and sleeps. Switch it off, or charge it.</div>
<p class="foot">Source: <code>PROJECT.md</code> &rarr; Wiring (Step B, B2, B3) and the pre-flight checklist, stage 5. Regenerate: <code>python3 tools/make_battery_sheet.py</code></p>
</body>"""

page = OUT + "/battery_stage5.html"
open(page, "w").write(HTML)
print("battery_stage5.html written")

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
js = OUT + "/_shot_battery.js"
open(js, "w").write(SHOT)
try:
    subprocess.run(["node", js, page, OUT + "/battery_stage5.png"], check=True)
    print("PNG written to", OUT + "/battery_stage5.png")
except (OSError, subprocess.CalledProcessError) as exc:
    print("No Playwright render (%s). HTML is at %s" % (exc, page))
finally:
    os.remove(js)
