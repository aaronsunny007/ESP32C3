// The clip's menu screens, ported from firmware/bag_clip/ui.cpp (uiMenuList, uiMusic,
// uiDino, uiFeed, uiMotivation, uiChoice, uiReminderEntry, drawInfo) and the labels and
// screen order in firmware/bag_clip/menu.cpp. Keep the two in step: when the firmware's
// layout changes, change it here too.
import { Gfx, W } from './gfx';
import {
  MOOD_EAT_A,
  MOOD_EAT_B,
  MOOD_HAPPY,
  MOTIVATION,
  MUSIC_PANDA_VIBE,
  MUSIC_PANDA_WAIT,
} from './assets';
import { decodeBase64 } from './base64';
import { centered, drawMarquee, PreviewState } from './screens';

const ICON_HEART = [0x6c, 0xfe, 0xfe, 0x7c, 0x38, 0x10, 0x00];

const FW_VERSION = '3.4.0';     // config.h
const DEVICE_NAME = 'BagClip';  // config.h
const SCROLL_PX_PER_S = [0, 12, 20, 30, 42, 60];

const DISC_X = 52, DISC_Y = 34, DISC_R = 13;
const MUSIC_PANDA_X = 0, MUSIC_PANDA_Y = 18;
const BOB_MS = 400;
const HINT_SWAP_MS = 3000;

const MOOD_HAPPY_PIC = decodeBase64(MOOD_HAPPY);
const EAT_A = decodeBase64(MOOD_EAT_A);
const EAT_B = decodeBase64(MOOD_EAT_B);
const VIBE = decodeBase64(MUSIC_PANDA_VIBE);
const WAIT = decodeBase64(MUSIC_PANDA_WAIT);
const PANDA = 64;   // PANDA_ANIM_W / H: the big panda pictures

/** Menu list, in the order menu.cpp shows it. */
export const MENU_LABELS = [
  'Music player', 'Panda run', 'Feed panda', 'Reminders', 'Motivation',
  'Show greeting', 'Brightness', 'Sound', 'Info', 'Power off', 'Exit',
] as const;
export const BRIGHT_NAMES = ['Low', 'Medium', 'High'] as const;
export const SOUND_NAMES = ['Off', 'Low', 'High'] as const;

/** The panda run game as the screen needs it (dino.h's DinoGame, as numbers). */
export type DinoView = {
  phase: 'ready' | 'running' | 'over';
  distance: number;                       // px run this game
  y: number;                              // height above the ground, px
  night: boolean;
  newBest: boolean;
  score: number;
  highScore: number;
  cacti: { x: number; w: number; h: number }[];
  snacks: { x: number; h: number }[];
  /** ms since the last leaf was munched (0 = never) and since the game ended. */
  munchAgoMs?: number;
  overAgoMs?: number;
};

/** The screen the menu is showing. */
export type MenuView =
  | { kind: 'list'; selected: number }
  | { kind: 'music'; st: PreviewState; now: number; discAngle?: number }
  | { kind: 'dino'; game: DinoView; now: number }
  | { kind: 'feed'; result: 'yum' | 'full'; streak: number; sinceMs: number }
  | { kind: 'motivation'; quote: number }
  | { kind: 'choice'; title: 'Brightness' | 'Sound'; names: readonly string[]; selected: number }
  | { kind: 'reminders'; entry: { text: string; when: string; index: number; total: number } | null }
  | { kind: 'info'; st: PreviewState; sourceApp: string; phoneBattery: number; clock?: string; batteryText: string };

// ---------- shared pieces ----------

/** Every menu screen's title bar: white, the name on the left, a hint or count on the right in black. */
function menuHeader(g: Gfx, left: string, right: string | null) {
  g.fillRect(0, 0, W, 11, true);
  g.textOn = false;
  g.printAt(3, 2, left);
  if (right) g.printAt(W - 3 - right.length * 6, 2, right);
  g.textOn = true;
}

/** Adafruit-style word wrap into at most maxLines lines of 21 characters. */
export function wrapLines(text: string, maxLines: number): string[] {
  const out: string[] = [];
  let p = text;
  while (p.length && out.length < maxLines) {
    p = p.replace(/^ +/, '');
    if (!p.length) break;
    let take = Math.min(p.length, 21);
    if (p.length > 21) {
      let cut = take;
      while (cut > 0 && p[cut] !== ' ') cut--;
      if (cut > 0) take = cut;
    }
    out.push(p.slice(0, take));
    p = p.slice(take);
  }
  return out;
}

// ---------- menu list ----------

export function drawMenuList(g: Gfx, labels: readonly string[], selected: number) {
  menuHeader(g, 'Menu', 'hold = OK');
  const rows = 4, rowH = 13, top = 13;
  const count = labels.length;
  const first = Math.min(Math.max(selected - 1, 0), Math.max(0, count - rows));
  for (let r = 0; r < rows && first + r < count; r++) {
    const i = first + r, y = top + r * rowH;
    if (i === selected) {
      g.fillRoundRect(0, y, W - 6, rowH - 1, 3, true);
      g.textOn = false;
    }
    g.printAt(5, y + 2, labels[i]);
    g.textOn = true;
  }
  // scroll bar: where the four rows sit in the whole list
  const trackH = rows * rowH - 1;
  const thumbH = Math.max(6, Math.trunc((trackH * rows) / count));
  const thumbY = top + Math.trunc(((trackH - thumbH) * first) / Math.max(1, count - rows));
  for (let y = top; y < top + trackH; y += 2) g.pixel(W - 2, y, true);
  g.fillRect(W - 3, thumbY, 3, thumbH, true);
}

// ---------- music player ----------

function drawDisc(g: Gfx, angle: number) {
  g.fillCircle(DISC_X, DISC_Y, DISC_R, true);
  g.drawCircle(DISC_X, DISC_Y, DISC_R - 3, false);   // grooves
  g.drawCircle(DISC_X, DISC_Y, DISC_R - 6, false);
  // two dark wedges across the record: they turn, so it looks like it spins
  const half = 0.3, r = DISC_R - 1;
  for (let k = 0; k < 2; k++) {
    const a = angle + k * Math.PI;
    g.fillTriangle(
      DISC_X, DISC_Y,
      Math.trunc(DISC_X + Math.cos(a - half) * r), Math.trunc(DISC_Y + Math.sin(a - half) * r),
      Math.trunc(DISC_X + Math.cos(a + half) * r), Math.trunc(DISC_Y + Math.sin(a + half) * r),
      false,
    );
  }
  g.fillCircle(DISC_X, DISC_Y, 3, false);            // label with the hole
  g.pixel(DISC_X, DISC_Y, true);
}

function drawMusicButtons(g: Gfx, playing: boolean) {
  const y = DISC_Y;
  g.fillRect(72, y - 6, 2, 13, true);                 // |<  previous
  g.fillTriangle(83, y - 6, 83, y + 6, 75, y, true);
  if (playing) {                                      // ||  pause (big)
    g.fillRoundRect(92, y - 8, 5, 17, 1, true);
    g.fillRoundRect(100, y - 8, 5, 17, 1, true);
  } else {                                            // >   play (big)
    g.fillTriangle(92, y - 9, 92, y + 9, 106, y, true);
  }
  g.fillTriangle(114, y - 6, 114, y + 6, 122, y, true); // >|  next
  g.fillRect(123, y - 6, 2, 13, true);
}

export function drawMusic(g: Gfx, st: PreviewState, now: number, discAngle = 0) {
  const playing = st.hasTrack && st.playing;
  if (st.hasTrack) {
    const speed = SCROLL_PX_PER_S[Math.min(Math.max(st.scrollSpeed, 1), 5)];
    drawMarquee(g, st.title, 0, 0, speed, now - st.trackSince);
    drawMarquee(g, st.artist, 0, 9, speed, now - st.trackSince);
  } else {
    g.printAt(0, 0, 'Nothing playing');
    g.printAt(0, 9, 'Start a song on phone');
  }

  const nodUp = playing && Math.floor(now / BOB_MS) % 2 === 1;
  g.bitmap(MUSIC_PANDA_X, MUSIC_PANDA_Y - (nodUp ? 1 : 0), playing ? VIBE : WAIT, 32, 32);
  drawDisc(g, discAngle);
  drawMusicButtons(g, playing);

  // progress: a thin line, filled up to where the song is
  if (st.hasTrack && st.durMs > 1) {
    const shown = st.posMs + (playing ? now - st.stampMs : 0);
    const w = Math.trunc((Math.min(Math.max(shown, 0), st.durMs) * W) / st.durMs);
    g.hline(0, 52, W);
    g.fillRect(0, 51, w, 3, true);
  }
  const hintA = '1:play 2:next 3:prev', hintB = 'hold: back to menu';
  centered(g, Math.floor(now / HINT_SWAP_MS) % 2 ? hintB : hintA, 56);
}

// ---------- panda run ----------

// The panda in Panda run, 20 x 18 ('#' = lit). Copied from firmware/bag_clip/ui.cpp.
const RUNNER_W = 20, RUNNER_H = 18;
const RUNNER_ROWS = [
  '.....###.......###..', '....#...#.....#...#.', '....#...#######...#.', '.....#############..',
  '.....#############..', '.....###..####..###.', '.....##..#.##..#.##.', '.....##....##....##.',
  '.....###..####..###.', '......######.#####..', '.......#########....', '....############....',
  '..#########.###.....', '..#########..##.....', '....########.#......', '....#########.......',
  '....###....###......', '....###....###......',
];
const RUNNER_LEGS_B = ['.....###..###.......', '......##..##........'];
const SIT_BODY = [
  '.......#########....', '....###########.##..', '...#############....', '..##############....',
  '..##############....', '..#############.....', '##.###########.#....', '####.........###....',
];
const DANCE_BODY = [
  '.......#########....', '..#.############.#..', '..###.#########.##..', '....###########.....',
  '....##########......', '....##########......', '....###....###......', '...###......###.....',
];
const STARS: ReadonlyArray<readonly [number, number]> = [[20, 12], [44, 22], [66, 10], [86, 30], [58, 34], [30, 30], [120, 34], [96, 12]];
const DINO_GROUND = 60, DINO_PX = 8;

function drawRows(g: Gfx, x: number, y: number, rows: readonly string[]) {
  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    let first = -1, last = -1;
    for (let c = 0; c < RUNNER_W; c++) if (row[c] === '#') { if (first < 0) first = c; last = c; }
    for (let c = first; first >= 0 && c <= last; c++) g.pixel(x + c, y + r, row[c] === '#');
  }
}

function drawDino(g: Gfx, x: number, y: number, legsB: boolean, pose = 0, chew = false) {
  drawRows(g, x, y, RUNNER_ROWS.slice(0, 10));              // the head, always the same
  if (pose === 1) {
    drawRows(g, x, y + 10, SIT_BODY);
    if (chew) g.hline(x + 11, y + 10, 2, false);           // mouth open
  } else if (pose === 2) {
    drawRows(g, x, y + 10, DANCE_BODY);
  } else {
    drawRows(g, x, y + 10, RUNNER_ROWS.slice(10, RUNNER_H - 2));
    drawRows(g, x, y + RUNNER_H - 2, legsB ? RUNNER_LEGS_B : RUNNER_ROWS.slice(RUNNER_H - 2));
  }
}

const LEAF = ['....##', '..####', '.####.', '##....'];
function drawLeaf(g: Gfx, x: number, y: number) {
  for (let r = 0; r < 4; r++)
    for (let c = 0; c < 6; c++)
      if (LEAF[r][c] === '#') g.pixel(x + c, y - 2 + r, true);
}

function drawBamboo(g: Gfx, x: number, ground: number, h: number, leafRight: boolean) {
  const top = ground - h;
  g.fillRect(x, top, 3, h, true);
  g.pixel(leafRight ? x : x + 2, top, false);             // the cut
  for (let y = ground - 5; y > top + 2; y -= 5) {
    g.pixel(x + 1, y - 1, false);
    g.hline(x - 1, y, 5, true);
  }
  const ly = top + 4, dir = leafRight ? 1 : -1, sx = leafRight ? x + 3 : x - 1;
  g.line(sx, ly, sx + 3 * dir, ly - 3);                    // leaf
  g.pixel(sx + 2 * dir, ly - 3, true);
}

function drawSky(g: Gfx, night: boolean, run: number, clouds: boolean, now: number) {
  const cx = 108, cy = 16;
  if (night) {
    g.fillCircle(cx, cy, 5, true);                         // crescent moon
    g.fillCircle(cx + 3, cy - 2, 5, false);
    const tw = Math.floor(now / 350);
    for (let i = 0; i < STARS.length; i++) {
      const sx = (((STARS[i][0] - Math.trunc(run / 16)) % W) + W) % W;   // they drift slowly
      const sy = STARS[i][1];
      if ((tw + i) % 4) g.pixel(sx, sy, true);
      else { g.pixel(sx - 1, sy, true); g.pixel(sx + 1, sy, true); }
    }
  } else {
    g.drawCircle(cx, cy, 4, true);                         // sun with rays
    for (let k = 0; k < 8; k++) {
      const a = (k * Math.PI) / 4;
      g.line(
        Math.trunc(cx + Math.cos(a) * 6), Math.trunc(cy + Math.sin(a) * 6),
        Math.trunc(cx + Math.cos(a) * 8), Math.trunc(cy + Math.sin(a) * 8),
      );
    }
    if (clouds) {
      for (let i = 0; i < 2; i++) {
        const x = W + 20 - ((Math.trunc(run / 6) + i * 70) % (W + 40)), y = 10 + i * 5;
        g.fillRoundRect(x, y + 3, 16, 5, 2, true);
        g.fillCircle(x + 5, y + 3, 3, true);
        g.fillCircle(x + 10, y + 2, 4, true);
        g.fillRoundRect(x + 1, y + 4, 14, 3, 1, false);
        g.fillCircle(x + 5, y + 3, 2, false);
        g.fillCircle(x + 10, y + 2, 3, false);
      }
    }
  }
}

export function drawDinoGame(g: Gfx, d: DinoView, now: number) {
  const ground = DINO_GROUND, px = DINO_PX;
  const run = Math.trunc(d.distance);
  if (d.phase !== 'over') drawSky(g, d.night, run, d.phase === 'running', now);
  for (let x = 0; x < W; x++) if ((x + run) % 9 < 7) g.pixel(x, ground, true);
  for (let i = 0; i < 4; i++) g.pixel(W - ((Math.trunc(run / 2) + i * 37) % W), ground + 2, true);
  for (const c of d.cacti) {
    const x = Math.trunc(c.x);
    drawBamboo(g, x, ground, c.h, true);
    if (c.w >= 8) drawBamboo(g, x + 5, ground, c.h - 4, false);
  }
  for (const s of d.snacks) {
    const sx = Math.trunc(s.x);
    drawLeaf(g, sx, ground - s.h + ((Math.floor(now / 250) + Math.trunc(sx / 9)) % 2));
  }

  const py = ground - RUNNER_H;
  if (d.phase === 'over') {
    const t = d.overAgoMs ?? 0;
    if (d.newBest) {                                       // dance: hop and swap legs each beat
      const beat = Math.floor(t / 300) % 2 === 1;
      drawDino(g, px, py - (beat ? 3 : 0), false, 2);
      for (let k = 0; k < 3; k++) {                        // sparkles around it
        if (Math.floor(t / 200 + k) % 3 === 0) {
          const sx = px + 3 + k * 8, sy = py - 6 - (k % 2) * 4;
          g.hline(sx - 1, sy, 3, true);
          g.vline(sx, sy - 1, 3, true);
        }
      }
    } else {                                               // sit and eat the stalk, bite by bite
      const bitten = Math.min(Math.floor(t / 700), 8);
      drawDino(g, px, py, false, 1, Math.floor(t / 350) % 2 === 1);
      g.fillRect(px + 17, py + 3 + bitten, 2, 15 - bitten, true);
      if (bitten < 8) g.line(px + 19, py + 5 + bitten, px + 21, py + 2 + bitten);   // its leaf
    }
  } else {
    const onGround = d.y < 0.5;
    const legsB = onGround && d.phase === 'running' && Math.floor(run / 6) % 2 === 1;
    drawDino(g, px, py - Math.trunc(d.y), legsB);
    if (d.munchAgoMs !== undefined && d.munchAgoMs < 500) {   // just caught a leaf: munch it, show the points
      g.line(px + 12, py - Math.trunc(d.y) + 10, px + 15, py - Math.trunc(d.y) + 8);
      g.printAt(px + 20, py - Math.trunc(d.y) - 2, '+10');
    }
  }

  // high score and score, top right, on black
  const hud = `HI ${String(d.highScore).padStart(5, '0')} ${String(d.score).padStart(5, '0')}`;
  g.fillRect(W - hud.length * 6 - 1, 0, hud.length * 6 + 1, 8, false);
  g.printAt(W - hud.length * 6, 0, hud);

  if (d.phase === 'ready') {
    centered(g, 'Tap to jump', 18);
    centered(g, 'hold = back', 30);
  } else if (d.phase === 'over') {
    g.fillRoundRect(30, 12, W - 34, 26, 4, false);
    g.drawRoundRect(30, 12, W - 34, 26, 4);
    const top = d.newBest ? 'NEW BEST!' : 'Game over';
    g.printAt(30 + Math.trunc((W - 34 - top.length * 6) / 2), 16, top);
    g.printAt(30 + Math.trunc((W - 34 - 10 * 6) / 2), 27, 'tap: again');
  }
}

// ---------- feed, motivation, choices, reminders, info ----------

export function drawFeed(g: Gfx, result: 'yum' | 'full', streak: number, sinceMs: number) {
  const munching = result !== 'full' && sinceMs < 3000;
  const pic = munching ? (Math.floor(sinceMs / 300) % 2 === 1 ? EAT_B : EAT_A) : MOOD_HAPPY_PIC;
  g.bitmap(0, 0, pic, PANDA, PANDA);
  const x = PANDA + 4;
  if (result === 'full') {
    g.printAt(x, 6, "I'm full!");
    g.printAt(x, 18, 'Come back');
    g.printAt(x, 28, 'tomorrow');
  } else if (munching) {
    g.printAt(x, 6, 'nom nom');
    g.printAt(x, 18, 'nom...');
  } else {
    g.printAt(x, 6, 'Yum!');
    g.printAt(x, 18, 'Thank you!');
    g.printAt(x, 32, `${streak} day${streak === 1 ? '' : 's'}`);
    g.printAt(x, 42, 'in a row');
    g.bitmap(W - 9, 6, ICON_HEART, 7, 7);
  }
  g.printAt(x, 56, 'hold:back');
}

export function drawMotivation(g: Gfx, quote: number) {
  const count = MOTIVATION.length;
  menuHeader(g, 'Motivation', `${quote + 1}/${count}`);
  const lines = wrapLines(MOTIVATION[quote], 4);
  const y = 14 + Math.trunc((40 - lines.length * 10) / 2);
  lines.forEach((line, i) => centered(g, line, y + i * 10));
  g.printAt(0, 56, 'tap: next hold: back');
}

export function drawChoice(g: Gfx, title: string, names: readonly string[], selected: number) {
  menuHeader(g, title, null);
  const w = 38, gap = 4;
  const x0 = Math.trunc((W - names.length * w - (names.length - 1) * gap) / 2);
  names.forEach((name, i) => {
    const x = x0 + i * (w + gap);
    if (i === selected) {
      g.fillRoundRect(x, 20, w, 18, 3, true);
      g.textOn = false;
    } else {
      g.drawRoundRect(x, 20, w, 18, 3);
    }
    g.printAt(x + Math.trunc((w - name.length * 6) / 2), 25, name);
    g.textOn = true;
  });
  g.printAt(1, 52, 'tap change  hold save');
}

export function drawReminders(g: Gfx, entry: { text: string; when: string; index: number; total: number } | null) {
  if (!entry) {
    menuHeader(g, 'Reminders', null);
    centered(g, 'No reminders set', 20);
    centered(g, 'Add them in the', 32);
    centered(g, 'Bag Clip app', 42);
    return;
  }
  menuHeader(g, 'Reminders', `${entry.index + 1}/${entry.total}`);
  centered(g, entry.when, 16);
  wrapLines(entry.text, 2).forEach((line, i) => centered(g, line, 30 + i * 11));
  g.printAt(0, 56, 'tap: next hold: back');
}

export function drawInfo(g: Gfx, st: PreviewState, sourceApp: string, phoneBattery: number, batteryText: string, clock?: string) {
  g.printAt(0, 0, `Bag Clip v${FW_VERSION}`);
  if (clock) g.printAt(W - 30, 0, clock);
  g.printAt(0, 12, st.appLinked ? 'Phone: app linked' : st.connected ? 'Phone: connected' : 'Phone: not connected');
  g.printAt(0, 22, sourceApp ? `From ${sourceApp}` : '');
  if (phoneBattery >= 0) {                                // tiny phone outline + %
    g.drawRect(W - 36, 22, 5, 7);
    g.pixel(W - 36 + 2, 22 + 5, true);
    g.printAt(W - 36 + 7, 22, `${phoneBattery}%`);
  }
  g.printAt(0, 34, `BT: ${DEVICE_NAME}`);
  g.printAt(0, 46, batteryText);
}

/** One menu screen, as the clip draws it. Returns nothing; the caller shows the Gfx. */
export function renderMenu(g: Gfx, view: MenuView) {
  g.clear();
  switch (view.kind) {
    case 'list': drawMenuList(g, MENU_LABELS, view.selected); break;
    case 'music': drawMusic(g, view.st, view.now, view.discAngle); break;
    case 'dino': drawDinoGame(g, view.game, view.now); break;
    case 'feed': drawFeed(g, view.result, view.streak, view.sinceMs); break;
    case 'motivation': drawMotivation(g, view.quote); break;
    case 'choice': drawChoice(g, view.title, view.names, view.selected); break;
    case 'reminders': drawReminders(g, view.entry); break;
    case 'info': drawInfo(g, view.st, view.sourceApp, view.phoneBattery, view.batteryText, view.clock); break;
  }
}
