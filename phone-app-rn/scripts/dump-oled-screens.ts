// Renders every panda-display screen state the simulator knows, with fixed inputs, and
// writes the pixels as JSON: { name: [0|1, ...128*64] }. tools/export_oled_screens.py turns
// that into XBM for Lopaka, 4x PNG previews and ASCII previews.
//
// The renderers are the app's own (src/oled/screens.ts and menu.ts), so these pictures
// match the clip's firmware in the same way the app's preview does.
//
// Run from the repository root (needs esbuild, which is not a project dependency):
//   esbuild phone-app-rn/scripts/dump-oled-screens.ts --bundle --platform=node --outfile=<scratch>/dump.cjs
//   node <scratch>/dump.cjs tools/oled_screens/screens.json
import fs from 'node:fs';
import path from 'node:path';
import { Gfx } from '../src/oled/gfx';
import { BRIGHT_NAMES, MenuView, SOUND_NAMES, DinoView, renderMenu } from '../src/oled/menu';
import { PreviewState, renderClip } from '../src/oled/screens';

const art = Uint8Array.from({ length: 128 }, (_, i) => ((i * 37) ^ ((i >> 2) * 11)) & 0xff);

// Same fixture as src/oled/__tests__/screens.test.ts, so the pictures match the tested ones.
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

const dino = (over: Partial<DinoView>): DinoView => ({
  phase: 'ready', distance: 0, y: 0, night: false, newBest: false,
  score: 0, highScore: 120, cacti: [], snacks: [], ...over,
});

const now = 101000;
const paused = state({ playing: false, art: null, onUsb: true });

type Scene = { name: string; draw: (g: Gfx) => void };

const clip = (name: string, s: PreviewState, t: number): Scene => ({
  name, draw: (g) => renderClip(g, s, t),
});
const menu = (name: string, v: MenuView): Scene => ({ name, draw: (g) => renderMenu(g, v) });

const scenes: Scene[] = [
  // Now playing and the idle panda (renderClip picks the screen from the state)
  clip('now_cover', state(), now),
  clip('now_scroll', state(), 104200),
  clip('now_dance', state(), 116000),
  clip('now_paused', paused, 117000),
  clip('idle_panda', state({ playing: false, art: null }), 200000),
  clip('ring', state({ ringingSince: 100000 }), 101500),
  clip('setup', state({ everPaired: false, connected: false, playing: false, hasTrack: false }), 100000),
  clip('pin', state({ pairing: true, connected: false }), 100000),

  // Menu screens
  menu('menu_list', { kind: 'list', selected: 0 }),
  menu('menu_list_scrolled', { kind: 'list', selected: 6 }),
  menu('music_playing', { kind: 'music', st: state(), now }),
  menu('music_nothing', { kind: 'music', st: state({ hasTrack: false, playing: false }), now }),
  menu('panda_run_ready', { kind: 'dino', game: dino({}), now }),
  menu('panda_run_running', {
    kind: 'dino',
    game: dino({ phase: 'running', distance: 300, y: 10, score: 40,
      cacti: [{ x: 90, w: 3, h: 8 }, { x: 150, w: 8, h: 12 }], snacks: [{ x: 60, h: 20 }] }),
    now,
  }),
  menu('panda_run_new_best', {
    kind: 'dino', now,
    game: dino({ phase: 'over', score: 150, highScore: 150, newBest: true, overAgoMs: 500 }),
  }),
  menu('panda_run_game_over', {
    kind: 'dino', now,
    game: dino({ phase: 'over', score: 80, highScore: 150, overAgoMs: 500 }),
  }),
  menu('feed_yum', { kind: 'feed', result: 'yum', streak: 3, sinceMs: 0 }),
  menu('feed_full', { kind: 'feed', result: 'full', streak: 0, sinceMs: 0 }),
  menu('motivation', { kind: 'motivation', quote: 0 }),
  menu('brightness', { kind: 'choice', title: 'Brightness', names: BRIGHT_NAMES, selected: 1 }),
  menu('sound', { kind: 'choice', title: 'Sound', names: SOUND_NAMES, selected: 1 }),
  menu('reminders_entry', {
    kind: 'reminders', entry: { text: 'Take meds', when: 'Mon 08:00', index: 0, total: 3 },
  }),
  menu('reminders_empty', { kind: 'reminders', entry: null }),
  menu('info', {
    kind: 'info', st: state(), sourceApp: 'Music', phoneBattery: 64, batteryText: '82%', clock: '10:24',
  }),
];

const out: Record<string, number[]> = {};
for (const scene of scenes) {
  const g = new Gfx();
  g.clear();
  scene.draw(g);
  out[scene.name] = Array.from(g.px);
}

const dest = process.argv[2];
if (!dest) throw new Error('usage: node dump.cjs <out.json>');
fs.mkdirSync(path.dirname(dest), { recursive: true });
fs.writeFileSync(dest, JSON.stringify(out));
console.log(`wrote ${Object.keys(out).length} screens to ${dest}`);
