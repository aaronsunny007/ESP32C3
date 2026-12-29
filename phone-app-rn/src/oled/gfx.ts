// A 128x64 one-bit frame buffer with the drawing calls the clip's firmware uses
// (Adafruit GFX), ported line for line so the app's preview matches the OLED pixel for
// pixel. Text is the classic 5x7 font in cp437 mode, size 1, transparent background.
import { FONT_5X7 } from './assets';
import { decodeBase64 } from './base64';

export const W = 128;
export const H = 64;

const font = decodeBase64(FONT_5X7);

export class Gfx {
  readonly px = new Uint8Array(W * H);
  private cx = 0;
  private cy = 0;
  /** Ink for text: 1 = white (the default), 0 = black (text on a white bar). */
  textOn = true;

  clear() {
    this.px.fill(0);
  }

  pixel(x: number, y: number, on = true) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    this.px[y * W + x] = on ? 1 : 0;
  }

  get(x: number, y: number): boolean {
    return this.px[y * W + x] === 1;
  }

  hline(x: number, y: number, w: number, on = true) {
    for (let i = 0; i < w; i++) this.pixel(x + i, y, on);
  }

  vline(x: number, y: number, h: number, on = true) {
    for (let i = 0; i < h; i++) this.pixel(x, y + i, on);
  }

  fillRect(x: number, y: number, w: number, h: number, on = true) {
    for (let j = 0; j < h; j++) this.hline(x, y + j, w, on);
  }

  drawRect(x: number, y: number, w: number, h: number) {
    this.hline(x, y, w);
    this.hline(x, y + h - 1, w);
    this.vline(x, y, h);
    this.vline(x + w - 1, y, h);
  }

  /** Adafruit_GFX::writeLine (Bresenham). */
  line(x0: number, y0: number, x1: number, y1: number) {
    const steep = Math.abs(y1 - y0) > Math.abs(x1 - x0);
    if (steep) [x0, y0, x1, y1] = [y0, x0, y1, x1];
    if (x0 > x1) [x0, x1, y0, y1] = [x1, x0, y1, y0];
    const dx = x1 - x0;
    const dy = Math.abs(y1 - y0);
    let err = Math.trunc(dx / 2);
    const ystep = y0 < y1 ? 1 : -1;
    for (; x0 <= x1; x0++) {
      if (steep) this.pixel(y0, x0);
      else this.pixel(x0, y0);
      err -= dy;
      if (err < 0) {
        y0 += ystep;
        err += dx;
      }
    }
  }

  private circleHelper(x0: number, y0: number, r: number, corner: number) {
    let f = 1 - r;
    let ddFx = 1;
    let ddFy = -2 * r;
    let x = 0;
    let y = r;
    while (x < y) {
      if (f >= 0) {
        y--;
        ddFy += 2;
        f += ddFy;
      }
      x++;
      ddFx += 2;
      f += ddFx;
      if (corner & 0x4) { this.pixel(x0 + x, y0 + y); this.pixel(x0 + y, y0 + x); }
      if (corner & 0x2) { this.pixel(x0 + x, y0 - y); this.pixel(x0 + y, y0 - x); }
      if (corner & 0x8) { this.pixel(x0 - y, y0 + x); this.pixel(x0 - x, y0 + y); }
      if (corner & 0x1) { this.pixel(x0 - y, y0 - x); this.pixel(x0 - x, y0 - y); }
    }
  }

  drawRoundRect(x: number, y: number, w: number, h: number, r: number) {
    r = Math.min(r, Math.trunc(Math.min(w, h) / 2));
    this.hline(x + r, y, w - 2 * r);
    this.hline(x + r, y + h - 1, w - 2 * r);
    this.vline(x, y + r, h - 2 * r);
    this.vline(x + w - 1, y + r, h - 2 * r);
    this.circleHelper(x + r, y + r, r, 1);
    this.circleHelper(x + w - r - 1, y + r, r, 2);
    this.circleHelper(x + w - r - 1, y + h - r - 1, r, 4);
    this.circleHelper(x + r, y + h - r - 1, r, 8);
  }

  /** Adafruit drawCircle (midpoint algorithm, one pixel outline). */
  drawCircle(x0: number, y0: number, r: number, on = true) {
    let f = 1 - r;
    let ddFx = 1;
    let ddFy = -2 * r;
    let x = 0;
    let y = r;
    this.pixel(x0, y0 + r, on);
    this.pixel(x0, y0 - r, on);
    this.pixel(x0 + r, y0, on);
    this.pixel(x0 - r, y0, on);
    while (x < y) {
      if (f >= 0) {
        y--;
        ddFy += 2;
        f += ddFy;
      }
      x++;
      ddFx += 2;
      f += ddFx;
      this.pixel(x0 + x, y0 + y, on); this.pixel(x0 - x, y0 + y, on);
      this.pixel(x0 + x, y0 - y, on); this.pixel(x0 - x, y0 - y, on);
      this.pixel(x0 + y, y0 + x, on); this.pixel(x0 - y, y0 + x, on);
      this.pixel(x0 + y, y0 - x, on); this.pixel(x0 - y, y0 - x, on);
    }
  }

  /** Adafruit fillCircleHelper: the half(s) of a filled circle named by cornermask (1 right, 2 left). */
  private fillCircleHelper(x0: number, y0: number, r: number, cornermask: number, delta: number, on = true) {
    let f = 1 - r;
    let ddFx = 1;
    let ddFy = -2 * r;
    let x = 0;
    let y = r;
    while (x < y) {
      if (f >= 0) {
        y--;
        ddFy += 2;
        f += ddFy;
      }
      x++;
      ddFx += 2;
      f += ddFx;
      if (cornermask & 1) {
        this.vline(x0 + x, y0 - y, 2 * y + 1 + delta, on);
        this.vline(x0 + y, y0 - x, 2 * x + 1 + delta, on);
      }
      if (cornermask & 2) {
        this.vline(x0 - x, y0 - y, 2 * y + 1 + delta, on);
        this.vline(x0 - y, y0 - x, 2 * x + 1 + delta, on);
      }
    }
  }

  /** Adafruit fillCircle. */
  fillCircle(x0: number, y0: number, r: number, on = true) {
    this.vline(x0, y0 - r, 2 * r + 1, on);
    this.fillCircleHelper(x0, y0, r, 3, 0, on);
  }

  /** Adafruit fillRoundRect. */
  fillRoundRect(x: number, y: number, w: number, h: number, r: number, on = true) {
    r = Math.min(r, Math.trunc(Math.min(w, h) / 2));
    this.fillRect(x + r, y, w - 2 * r, h, on);
    this.fillCircleHelper(x + w - r - 1, y + r, r, 1, h - 2 * r - 1, on);
    this.fillCircleHelper(x + r, y + r, r, 2, h - 2 * r - 1, on);
  }

  /** Adafruit fillTriangle (integer scanlines, the same rounding as the firmware). */
  fillTriangle(x0: number, y0: number, x1: number, y1: number, x2: number, y2: number, on = true) {
    const pts = [[x0, y0], [x1, y1], [x2, y2]].sort((p, q) => p[1] - q[1]);
    const [ax, ay] = pts[0];
    const [bx, by] = pts[1];
    const [cx, cy] = pts[2];
    const span = (xa: number, xb: number, y: number) => {
      const lo = Math.min(xa, xb), hi = Math.max(xa, xb);
      this.hline(lo, y, hi - lo + 1, on);
    };
    if (ay === cy) {
      span(Math.min(ax, bx, cx), Math.max(ax, bx, cx), ay);
      return;
    }
    const dx01 = bx - ax, dy01 = by - ay;
    const dx02 = cx - ax, dy02 = cy - ay;
    const dx12 = cx - bx, dy12 = cy - by;
    let sa = 0, sb = 0;
    const lastTop = by === cy ? by : by - 1;
    for (let y = ay; y <= lastTop; y++) {
      const a = ax + (dy01 ? Math.trunc(sa / dy01) : 0);
      const b = ax + Math.trunc(sb / dy02);
      sa += dx01;
      sb += dx02;
      span(a, b, y);
    }
    sa = dx12 * (by - by);
    sb = dx02 * (by - ay);
    for (let y = by; y <= cy; y++) {
      const a = bx + (dy12 ? Math.trunc(sa / dy12) : 0);
      const b = ax + Math.trunc(sb / dy02);
      sa += dx12;
      sb += dx02;
      span(a, b, y);
    }
  }

  /** Adafruit drawBitmap: rows MSB-first, 1 = lit; 0 bits are left alone. */
  bitmap(x: number, y: number, data: Uint8Array | readonly number[], w: number, h: number) {
    const byteWidth = (w + 7) >> 3;
    let b = 0;
    for (let j = 0; j < h; j++) {
      for (let i = 0; i < w; i++) {
        if (i & 7) b = (b << 1) & 0xff;
        else b = data[j * byteWidth + (i >> 3)] ?? 0;
        if (b & 0x80) this.pixel(x + i, y + j);
      }
    }
  }

  cursor(x: number, y: number) {
    this.cx = x;
    this.cy = y;
  }

  private char(x: number, y: number, c: number, size: number) {
    if (x >= W || y >= H || x + 6 * size - 1 < 0 || y + 8 * size - 1 < 0) return;
    for (let i = 0; i < 5; i++) {
      let line = font[c * 5 + i];
      for (let j = 0; j < 8; j++, line >>= 1) {
        if (!(line & 1)) continue;
        if (size === 1) this.pixel(x + i, y + j, this.textOn);
        else this.fillRect(x + i * size, y + j * size, size, size, this.textOn);
      }
    }
  }

  /** print(): one byte per character, 6 px apart (times the text size), no wrapping. */
  print(text: string, size = 1) {
    for (let k = 0; k < text.length; k++) {
      const c = text.charCodeAt(k) & 0xff;
      if (c === 10 || c === 13) continue;
      this.char(this.cx, this.cy, c, size);
      this.cx += 6 * size;
    }
  }

  printAt(x: number, y: number, text: string, size = 1) {
    this.cursor(x, y);
    this.print(text, size);
  }
}
