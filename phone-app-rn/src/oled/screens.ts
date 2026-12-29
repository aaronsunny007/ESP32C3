// The clip's screens, ported from firmware/bag_clip/ui.cpp (drawNowPlaying, drawPanda,
// uiRing, the setup screen) and the screen choice in bag_clip.ino (pickScreen). Keep the
// two in step: when the firmware's layout changes, change it here too.
import { Gfx, W, H } from './gfx';
import {
  MOOD_HAPPY,
  MUSIC_PANDA_VIBE,
  MUSIC_PANDA_WAIT,
  PANDA_FRAMES,
  PANDA_REST_STEP,
  PANDA_SEQ,
} from './assets';
import { decodeBase64 } from './base64';

const ICON_PLAY = [0x40, 0x60, 0x70, 0x78, 0x70, 0x60, 0x40];
const ICON_PAUSE = [0x6c, 0x6c, 0x6c, 0x6c, 0x6c, 0x6c, 0x6c];
const ICON_BT = [0x30, 0x28, 0xa8, 0x70, 0xa8, 0x28, 0x30];
const ICON_NOTE = [0x1e, 0x12, 0x12, 0x12, 0x76, 0xf6, 0x60];

const ART_SIZE = 32;
const PANDA_W = 64;
const SCROLL_PAUSE_MS = 1500;
const SCROLL_GAP_PX = 30;
const SCROLL_PX_PER_S = [0, 12, 20, 30, 42, 60];
const DANCE_EVERY_S = 15;
const DANCE_FOR_S = 5;
const PAUSED_TO_PANDA_MS = 10_000;
const DEVICE_NAME = 'BagClip';

const frames = decodeBase64(PANDA_FRAMES);
const vibe = decodeBase64(MUSIC_PANDA_VIBE);
const wait = decodeBase64(MUSIC_PANDA_WAIT);
const happy = decodeBase64(MOOD_HAPPY);
const SEQ_TOTAL = PANDA_SEQ.reduce((sum, [, ms]) => sum + ms, 0);

export function pandaFrame(index: number): Uint8Array {
  return frames.subarray(index * 512, index * 512 + 512);
}

/** The frame the idle panda shows at `ms` into its loop (or its resting frame). */
export function pandaFrameAt(ms: number, resting = false): number {
  if (resting) return PANDA_SEQ[PANDA_REST_STEP][0];
  let t = ((ms % SEQ_TOTAL) + SEQ_TOTAL) % SEQ_TOTAL;
  for (const [frame, len] of PANDA_SEQ) {
    if (t < len) return frame;
    t -= len;
  }
  return PANDA_SEQ[0][0];
}

/** The clip's font only has plain ASCII: "Beyoncé" becomes "Beyonce", other scripts "?".
 *  Same rules as MediaListener.clean in the engine. */
export function clipText(s: string, max = 90): string {
  let plain = s;
  try {
    plain = s.normalize('NFD').replace(/[̀-ͯ᪰-᫿᷀-᷿⃐-⃿︠-︯]+/g, '');
  } catch {
    // no normalize(): keep the text as it is
  }
  let out = '';
  for (let i = 0; i < plain.length; i++) {
    const c = plain.charCodeAt(i);
    out += c === 10 || c === 13 ? ' ' : c >= 32 && c <= 126 ? plain[i] : '?';
  }
  return out.slice(0, max);
}

export function formatTime(ms: number): string {
  const s = Math.max(0, Math.trunc(ms / 1000));
  const pad = (n: number) => String(n).padStart(2, '0');
  if (s >= 3600) return `${Math.trunc(s / 3600)}:${pad(Math.trunc(s / 60) % 60)}:${pad(s % 60)}`;
  return `${Math.trunc(s / 60)}:${pad(s % 60)}`;
}

export type PreviewState = {
  /** The clip's own text (already ASCII via clipText). */
  title: string;
  artist: string;
  next: string;
  hasTrack: boolean;
  playing: boolean;
  /** Position when it was last known, and the time (ms, same clock as `now`) it was. */
  posMs: number;
  stampMs: number;
  durMs: number;
  /** When the song changed (marquee restarts) and when it last played. */
  trackSince: number;
  lastPlayingAt: number;
  art: Uint8Array | null;
  showArt: boolean;
  scrollSpeed: number;
  connected: boolean;
  appLinked: boolean;
  everPaired: boolean;
  /** Clip battery in %, -1 = no battery divider fitted; onUsb = charging/USB power. */
  battery: number;
  onUsb: boolean;
  /** Set while Ring my clip is ringing: when it started. */
  ringingSince: number | null;
  /** The phone is asking for the PIN, so the clip shows it. */
  pairing: boolean;
  dimmed: boolean;
};

export type ScreenName = 'now' | 'panda' | 'ring' | 'setup' | 'pin';

export function pickScreen(s: PreviewState, now: number): ScreenName {
  if (s.pairing) return 'pin';
  if (s.ringingSince !== null) return 'ring';
  if (s.playing) return 'now';
  if (s.hasTrack && s.lastPlayingAt && now - s.lastPlayingAt < PAUSED_TO_PANDA_MS) return 'now';
  if (!s.connected && !s.everPaired) return 'setup';
  return 'panda';
}

export function centered(g: Gfx, text: string, y: number, size = 1) {
  const w = text.length * 6 * size;
  g.printAt(Math.max(0, Math.trunc((W - w) / 2)), y, text, size);
}

export function drawBattery(g: Gfx, s: PreviewState, xRight: number, y: number) {
  if (s.battery < 0) return;
  const x = xRight - 13;
  g.drawRect(x, y, 12, 7);
  g.fillRect(x + 12, y + 2, 1, 3);
  let txt: string;
  if (s.onUsb) {
    g.line(x + 7, y + 1, x + 4, y + 3);
    g.line(x + 4, y + 3, x + 7, y + 3);
    g.line(x + 7, y + 3, x + 4, y + 5);
    txt = 'USB';
  } else {
    const fill = Math.trunc((s.battery * 8 + 50) / 100);
    if (fill) g.fillRect(x + 2, y + 2, fill, 3);
    txt = `${s.battery}%`;
  }
  g.printAt(x - 2 - txt.length * 6, y, txt);
}

export function drawBt(g: Gfx, x: number, y: number, connected: boolean) {
  g.bitmap(x, y, ICON_BT, 7, 7);
  if (!connected) {
    g.line(x + 7, y, x + 9, y + 2);
    g.line(x + 9, y, x + 7, y + 2);
  }
}

export function drawMarquee(g: Gfx, text: string, x0: number, y: number, speedPx: number, sinceMs: number) {
  const w = text.length * 6;
  const area = W - x0;
  if (w <= area || speedPx <= 0) {
    g.printAt(x0, y, text);
    return;
  }
  const loopPx = w + SCROLL_GAP_PX;
  const scrollMs = Math.trunc((loopPx * 1000) / speedPx);
  const t = Math.max(0, sinceMs) % (SCROLL_PAUSE_MS + scrollMs);
  const off = t < SCROLL_PAUSE_MS ? 0 : Math.trunc(((t - SCROLL_PAUSE_MS) * speedPx) / 1000);
  g.printAt(x0 - off, y, text);
  g.printAt(x0 - off + loopPx, y, text);
}

export function drawNowPlaying(g: Gfx, s: PreviewState, now: number) {
  const speed = SCROLL_PX_PER_S[Math.min(5, Math.max(1, s.scrollSpeed))];
  const art = s.showArt && s.art !== null && s.art.length === 128;
  const sec = Math.trunc(now / 1000);
  const dance = !art || (s.playing && sec % DANCE_EVERY_S >= DANCE_EVERY_S - DANCE_FOR_S);
  const x0 = ART_SIZE + 4;
  const since = now - s.trackSince;

  drawMarquee(g, s.title.slice(0, 95), x0, 11, speed, since);
  drawMarquee(g, s.artist.slice(0, 63), x0, 22, speed, since);
  if (s.next) drawMarquee(g, `\x10 ${s.next.slice(0, 95)}`, x0, 33, speed, since);
  g.fillRect(0, 9, x0, 34, false);
  if (!dance && s.art) {
    g.bitmap(0, 10, s.art, ART_SIZE, ART_SIZE);
  } else if (s.playing) {
    const beat = Math.trunc(now / 300);
    const SWAY = [0, 1, 0, -1];
    g.bitmap(1 + SWAY[beat % 4], 10 + (beat % 2), vibe, 32, 32);
    if (beat % 4 < 2) g.bitmap(27, 9 + (beat % 2), ICON_NOTE, 7, 7);
  } else {
    g.bitmap(1, 10, wait, 32, 32);
  }
  // status bar
  g.bitmap(0, 0, s.playing ? ICON_PLAY : ICON_PAUSE, 7, 7);
  drawBt(g, 11, 0, s.connected);
  drawBattery(g, s, W, 0);

  const known = s.durMs > 1;
  let shown = s.posMs + (s.playing ? now - s.stampMs : 0);
  shown = known ? Math.min(Math.max(shown, 0), s.durMs) : Math.max(0, shown);
  const el = formatTime(shown);
  const tot = known ? formatTime(s.durMs) : '--:--';
  g.fillRect(0, 45, W, 19, false);
  g.printAt(0, 46, el);
  g.printAt(W - tot.length * 6, 46, tot);
  const barW = known ? Math.trunc((shown * (W - 4)) / s.durMs) : 0;
  g.drawRoundRect(0, 56, W, 8, 3);
  g.fillRect(2, 58, barW, 4);
}

/** The idle panda (the moods that depend on the clip's own clock and feeding are left out). */
export function drawPanda(g: Gfx, s: PreviewState, now: number) {
  const py = (H - 64) / 2;
  g.bitmap(0, py, pandaFrame(pandaFrameAt(now, s.dimmed)), PANDA_W, 64);
  const x = PANDA_W + 4;
  if (!s.connected) {
    g.printAt(x, 6, 'Phone not');
    g.printAt(x, 16, 'connected');
    g.printAt(x, 28, 'zzz');
  } else if (!s.appLinked) {
    g.printAt(x, 6, 'Open the');
    g.printAt(x, 16, 'Bag Clip');
    g.printAt(x, 26, 'app');
  } else if (s.hasTrack && !s.playing) {
    g.printAt(x, 6, 'Paused');
    g.printAt(x, 18, 'tap to');
    g.printAt(x, 28, 'play');
  } else {
    g.printAt(x, 6, 'Nothing');
    g.printAt(x, 16, 'playing');
    g.bitmap(x + 46, 26, ICON_NOTE, 7, 7);
    g.printAt(x, 28, 'zzz');
  }
  drawBt(g, x, 44, s.connected);
  drawBattery(g, s, W, 55);
}

export function drawRing(g: Gfx, ms: number) {
  g.bitmap(0, Math.trunc(ms / 250) % 2 ? 2 : 0, happy, PANDA_W, 64);
  const x = PANDA_W + 4;
  g.printAt(x, 6, 'Here I am!');
  for (let i = 0; i < 3; i++) {
    const y = 46 - (Math.trunc(ms / 40 + i * 10) % 28);
    g.bitmap(x + 4 + i * 18, y, ICON_NOTE, 7, 7);
  }
  g.printAt(x, 56, 'tap: stop');
}

export function drawSetup(g: Gfx) {
  g.bitmap(0, 0, ICON_BT, 7, 7);
  centered(g, 'Set me up!', 4);
  centered(g, 'Open the Bag Clip', 22);
  centered(g, 'app, tap Find clip,', 32);
  centered(g, 'then type the PIN:', 42);
  centered(g, DEVICE_NAME, 54);
}

/** The PIN screen. The app never learns the PIN (only the clip and Android's pairing
 *  dialog know it), so its digits are shown as stars. */
export function drawPin(g: Gfx) {
  centered(g, 'Bluetooth PIN', 6);
  centered(g, '******', 24, 2);
  centered(g, 'type it on your phone', 50);
}

/** Renders what the clip shows at time `now` (ms) into `g`. */
export function renderClip(g: Gfx, s: PreviewState, now: number): ScreenName {
  g.clear();
  const screen = pickScreen(s, now);
  if (screen === 'now') drawNowPlaying(g, s, now);
  else if (screen === 'ring') drawRing(g, now - (s.ringingSince ?? now));
  else if (screen === 'setup') drawSetup(g);
  else if (screen === 'pin') drawPin(g);
  else drawPanda(g, s, now);
  return screen;
}
