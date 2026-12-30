// The clip's text formats (PROJECT.md, "Bluetooth protocol").

export type ClipSettings = {
  brightness: number; // 1-255
  dim: number; // seconds, 0 = never
  sleep: number; // minutes, 0 = never
  scroll: number; // 1-5
  art: boolean;
  /** 0 off, 1 low, 2 high; null = this clip's firmware has no sound. */
  sound: 0 | 1 | 2 | null;
};

export const DEFAULT_SETTINGS: ClipSettings = { brightness: 200, dim: 8, sleep: 5, scroll: 3, art: true, sound: null };

const clamp = (v: number, lo: number, hi: number) => Math.min(hi, Math.max(lo, v));

function pairs(text: string, sep: RegExp): Record<string, string> {
  const out: Record<string, string> = {};
  for (const part of text.split(sep)) {
    const i = part.indexOf('=');
    if (i > 0) out[part.slice(0, i).trim()] = part.slice(i + 1);
  }
  return out;
}

/** "brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2" → settings. */
export function parseSettings(text: string | null): ClipSettings | null {
  if (!text) return null;
  const kv = pairs(text, /;/);
  const num = (k: string, d: number) => {
    const n = parseInt(kv[k] ?? '', 10);
    return Number.isFinite(n) ? n : d;
  };
  const sound = kv.sound === undefined ? null : (clamp(num('sound', 2), 0, 2) as 0 | 1 | 2);
  return {
    brightness: clamp(num('brightness', DEFAULT_SETTINGS.brightness), 1, 255),
    dim: clamp(num('dim', DEFAULT_SETTINGS.dim), 0, 3600),
    sleep: clamp(num('sleep', DEFAULT_SETTINGS.sleep), 0, 240),
    scroll: clamp(num('scroll', DEFAULT_SETTINGS.scroll), 1, 5),
    art: (kv.art ?? '1') === '1',
    sound,
  };
}

/** Settings → the line the clip accepts. `sound` is only sent when the clip has sound:
 *  older firmware refuses the whole line with an unknown key in it. */
export function formatSettings(s: ClipSettings): string {
  let text =
    `brightness=${clamp(Math.round(s.brightness), 1, 255)};dim=${clamp(Math.round(s.dim), 0, 3600)};` +
    `sleep=${clamp(Math.round(s.sleep), 0, 240)};scroll=${clamp(Math.round(s.scroll), 1, 5)};art=${s.art ? 1 : 0}`;
  if (s.sound !== null) text += `;sound=${s.sound}`;
  return text;
}

export function sameSettings(a: ClipSettings | null, b: ClipSettings | null): boolean {
  return !!a && !!b && formatSettings(a) === formatSettings(b);
}

export type ClipStatus = {
  firmware: string | null;
  mode: string | null;
  /** %, or -1 when no battery divider is fitted (BATT_FITTED 0). */
  battery: number;
  millivolts: number | null;
  onUsb: boolean;
  appLinked: boolean;
  /** Which screen the clip has: "ssd1306" (0.96") or "sh1106" (1.3"); null on older firmware. */
  oled: string | null;
};

/** "ssd1306" → "0.96-inch screen", "sh1106" → "1.3-inch screen". */
export function screenName(oled: string | null): string | null {
  if (oled === 'ssd1306') return '0.96-inch screen';
  if (oled === 'sh1106') return '1.3-inch screen';
  return null;
}

/** "fw=3.2.0\nmode=ble\nbat=80\nmv=3950\nusb=0\napp=1\n…" → status. */
export function parseStatus(text: string | null): ClipStatus | null {
  if (!text) return null;
  const kv = pairs(text, /\n/);
  const int = (k: string) => {
    const n = parseInt(kv[k] ?? '', 10);
    return Number.isFinite(n) ? n : null;
  };
  const bat = int('bat');
  const mv = int('mv');
  return {
    firmware: kv.fw?.trim() || null,
    mode: kv.mode?.trim() || null,
    battery: bat === null ? -1 : clamp(bat, -1, 100),
    millivolts: mv !== null && mv > 0 ? mv : null,
    onUsb: kv.usb === '1',
    appLinked: kv.app === '1',
    oled: kv.oled?.trim() || null,
  };
}
