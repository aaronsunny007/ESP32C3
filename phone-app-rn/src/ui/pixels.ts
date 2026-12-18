// 1-bit pictures → one SVG path. Each row's lit runs become one rectangle, so a whole
// 128x64 frame is a few hundred path segments instead of 8192 rectangles.

/** From a frame buffer (one byte per pixel, 1 = lit). `gap` leaves a thin dark line
 *  between rows, like the OLED's pixel grid. */
export function bufferPath(px: Uint8Array, w: number, h: number, gap = 0): string {
  const inset = gap / 2;
  const hh = 1 - gap;
  let d = '';
  for (let y = 0; y < h; y++) {
    let x = 0;
    while (x < w) {
      if (!px[y * w + x]) {
        x++;
        continue;
      }
      const start = x;
      while (x < w && px[y * w + x]) x++;
      d += `M${start} ${y + inset}h${x - start}v${hh}h${start - x}z`;
    }
  }
  return d;
}

/** From an Adafruit drawBitmap picture (rows MSB-first). */
export function bitmapToBuffer(bits: Uint8Array, w: number, h: number): Uint8Array {
  const out = new Uint8Array(w * h);
  const bw = (w + 7) >> 3;
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++) if (bits[y * bw + (x >> 3)] & (0x80 >> (x & 7))) out[y * w + x] = 1;
  return out;
}

/** Each lit pixel as its own slightly rounded square: a carved block's print. */
export function stampPath(px: Uint8Array, w: number, h: number, size = 0.86): string {
  const m = (1 - size) / 2;
  let d = '';
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++)
      if (px[y * w + x]) d += `M${x + m} ${y + m}h${size}v${size}h${-size}z`;
  return d;
}

/** OLED art is light-on-dark: the panda's white fur is lit and its black patches are the
 *  dark screen showing through. Printed in ink on cloth that would flip the panda, so
 *  ink the dark parts inside its outline (eye patches, ears) plus the outline itself,
 *  and leave the lit fur as bare cloth. */
export function oledToInk(px: Uint8Array, w: number, h: number): Uint8Array {
  const outside = new Uint8Array(w * h);
  const stack: number[] = [];
  const push = (x: number, y: number) => {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    const i = y * w + x;
    if (outside[i] || px[i]) return;
    outside[i] = 1;
    stack.push(i);
  };
  for (let x = 0; x < w; x++) { push(x, 0); push(x, h - 1); }
  for (let y = 0; y < h; y++) { push(0, y); push(w - 1, y); }
  while (stack.length) {
    const i = stack.pop()!;
    const x = i % w;
    const y = (i - x) / w;
    push(x + 1, y); push(x - 1, y); push(x, y + 1); push(x, y - 1);
  }
  const out = new Uint8Array(w * h);
  const isOut = (x: number, y: number) => x < 0 || y < 0 || x >= w || y >= h || outside[y * w + x] === 1;
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++) {
      const i = y * w + x;
      if (outside[i]) continue;
      if (!px[i]) out[i] = 1; // dark inside the panda: patches, ears, eyes' surround
      else if (isOut(x + 1, y) || isOut(x - 1, y) || isOut(x, y + 1) || isOut(x, y - 1)) out[i] = 1; // outline
    }
  return out;
}
