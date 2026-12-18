// The preview must match the clip pixel for pixel. The .pbm fixtures are the firmware's
// real ui.cpp rendered on Linux with stub Arduino/OLED headers (firmware_sim_main.cpp
// sets up the same states as below). Regenerate them when the firmware's layout changes.
import fs from 'node:fs';
import path from 'node:path';
import { Gfx, W, H } from '../gfx';
import { clipText, drawNowPlaying, drawRing, formatTime, PreviewState } from '../screens';

function readPbm(name: string): Uint8Array {
  const text = fs.readFileSync(path.join(__dirname, 'fixtures', `${name}.pbm`), 'utf8');
  const bits = text.split('\n').slice(2).join('').replace(/[^01]/g, '');
  expect(bits.length).toBe(W * H);
  return Uint8Array.from(bits, (c) => (c === '1' ? 1 : 0));
}

function diff(a: Uint8Array, b: Uint8Array): string[] {
  const out: string[] = [];
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) out.push(`(${i % W},${Math.trunc(i / W)})`);
  return out;
}

const art = Uint8Array.from({ length: 128 }, (_, i) => ((i * 37) ^ ((i >> 2) * 11)) & 0xff);

function state(over: Partial<PreviewState> = {}): PreviewState {
  return {
    title: 'Kesariya (From Brahmastra) - a long title that scrolls',
    artist: 'Arijit Singh',
    next: 'Apna Bana Le',
    hasTrack: true,
    playing: true,
    posMs: 61000,
    stampMs: 100000,
    durMs: 268000,
    trackSince: 100000,
    lastPlayingAt: 100000,
    art,
    showArt: true,
    scrollSpeed: 3,
    connected: true,
    appLinked: true,
    everPaired: true,
    battery: 82,
    onUsb: false,
    ringingSince: null,
    pairing: false,
    dimmed: false,
    ...over,
  };
}

describe('preview matches the firmware', () => {
  test.each([
    ['a_now_art', state(), 101000],
    ['b_now_scroll', state(), 104200],
    ['c_now_dance', state(), 116000],
    ['d_now_paused', state({ playing: false, art: null, onUsb: true }), 117000],
  ] as const)('%s', (name, s, now) => {
    const g = new Gfx();
    drawNowPlaying(g, s, now);
    expect(diff(g.px, readPbm(name))).toEqual([]);
  });

  test('ring', () => {
    const g = new Gfx();
    drawRing(g, 800);
    expect(diff(g.px, readPbm('e_ring'))).toEqual([]);
  });
});

describe('text for the clip', () => {
  test('accents become plain letters, other scripts "?"', () => {
    expect(clipText('Beyoncé – Halo')).toBe('Beyonce ? Halo');
    expect(clipText('केसरिया')).toMatch(/^\?+$/);
    expect(clipText('a\nb')).toBe('a b');
    expect(clipText('x'.repeat(120))).toHaveLength(90);
  });

  test('times', () => {
    expect(formatTime(61000)).toBe('1:01');
    expect(formatTime(3_725_000)).toBe('1:02:05');
    expect(formatTime(-5)).toBe('0:00');
  });
});
