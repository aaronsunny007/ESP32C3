// Demo engine for the web build (npx expo start --web): no Bluetooth, no clip. It plays a
// made-up song so the screens can be designed and checked in a browser. Pick a state
// with ?demo=connected|nothing|asleep|pairing|setup|setup-music|setup-find (default:
// connected). Everything here is sample data, never shown in the real app.
import type { Engine, Reminder, ScanResult, Snapshot } from './types';

const demo =
  (typeof window !== 'undefined' && new URLSearchParams(window.location.search).get('demo')) ||
  'connected';

// A sample 32x32 cover: a dithered sun over hills.
function sampleArt(): string {
  const bytes = new Uint8Array(128);
  for (let y = 0; y < 32; y++) {
    for (let x = 0; x < 32; x++) {
      const sun = (x - 21) ** 2 + (y - 11) ** 2 < 36;
      const hill = y > 22 + Math.round(3 * Math.sin(x / 4));
      const sky = y < 22 && (x + y) % 4 === 0 && y > 16;
      if (sun || hill || sky) bytes[y * 4 + (x >> 3)] |= 0x80 >> (x & 7);
    }
  }
  let s = '';
  bytes.forEach((b) => (s += String.fromCharCode(b)));
  return btoa(s);
}

const base: Snapshot = {
  phase: 'connected',
  stateText: 'Connected',
  tapsAvailable: true,
  address: 'C8:F0:9E:4A:21:7B',
  scanning: false,
  settings: 'brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2',
  status: 'fw=3.2.0\nmode=ble\nbat=76\nmv=3912\nusb=0\napp=1\nplaying=1\ntitle=Kesariya\nartist=Arijit Singh\nnext=',
  bluetoothGranted: true,
  mediaGranted: true,
  listenerRunning: true,
  batteryUnrestricted: false,
  locationNeeded: false,
  sdkInt: 35,
  hasTrack: true,
  title: 'Kesariya (From "Brahmāstra")',
  artist: 'Arijit Singh, Pritam',
  app: 'Spotify',
  next: 'Apna Bana Le',
  playing: true,
  posMs: 61_000,
  stampMs: Date.now(),
  durMs: 268_000,
  art: sampleArt(),
};

function initial(): Snapshot {
  switch (demo) {
    case 'nothing':
      return { ...base, hasTrack: false, playing: false, title: '', artist: '', app: '', next: '', art: '' };
    case 'asleep':
      return { ...base, phase: 'asleep', stateText: 'Clip asleep or out of range', status: null };
    case 'pairing':
      return { ...base, phase: 'pairing', stateText: 'Pairing: type the PIN shown on the clip' };
    case 'setup':
      return { ...base, phase: 'noperm', bluetoothGranted: false, mediaGranted: false, address: null, settings: null, status: null };
    case 'setup-music':
      return { ...base, phase: 'unset', mediaGranted: false, address: null, settings: null, status: null };
    case 'setup-find':
      return { ...base, phase: 'unset', address: null, settings: null, status: null };
    default:
      return base;
  }
}

let snap = initial();
const changeListeners = new Set<(s: Snapshot) => void>();
const scanListeners = new Set<(r: ScanResult) => void>();

function update(patch: Partial<Snapshot>) {
  snap = { ...snap, ...patch };
  changeListeners.forEach((cb) => cb(snap));
}

let scanTimer: ReturnType<typeof setTimeout> | undefined;

// Sample reminders for the design preview; they live in memory only.
let demoReminders: Reminder[] = [
  { id: 1, atMs: Date.now() + 2 * 3600_000, text: 'Drink water', repeatMin: 60, sound: true },
  { id: 2, atMs: Date.now() + 26 * 3600_000, text: 'Call Amma', repeatMin: 0, sound: false },
];
let demoNextId = 3;

export const engine: Engine = {
  getSnapshot: () => snap,
  refresh: () => update({}),
  startScan: () => {
    update({ scanning: true });
    scanTimer = setTimeout(() => {
      update({ scanning: false, address: base.address, phase: 'pairing', stateText: base.stateText });
      scanListeners.forEach((cb) => cb({ result: 'found', detail: base.address }));
      setTimeout(() => update({ phase: 'connected', stateText: 'Connected', settings: base.settings, status: base.status }), 2500);
    }, 1800);
  },
  stopScan: () => {
    clearTimeout(scanTimer);
    update({ scanning: false });
  },
  forget: () => update({ address: null, phase: 'unset', stateText: 'Not set up', settings: null, status: null }),
  ring: () => snap.phase === 'connected',
  saveSettings: (text) => {
    if (snap.phase !== 'connected') return false;
    setTimeout(() => update({ settings: text }), 600);
    return true;
  },
  openMusicAccess: () => {
    setTimeout(() => update({ mediaGranted: true, listenerRunning: true }), 800);
    return true;
  },
  openAppInfo: () => true,
  openBatterySettings: () => {
    setTimeout(() => update({ batteryUnrestricted: true }), 800);
    return true;
  },
  enableBluetooth: () => true,
  openBluetoothSettings: () => true,
  openLocationSettings: () => true,
  openUrl: (url) => {
    window.open(url, '_blank', 'noopener');
    return true;
  },
  getReminders: () => demoReminders.map((r) => ({ ...r })),
  addReminder: (atMs, text, repeatMin, sound) => {
    if (demoReminders.length >= 8 || atMs <= Date.now()) return null;
    const r: Reminder = { id: demoNextId++, atMs, text: text.slice(0, 24), repeatMin, sound };
    demoReminders = [...demoReminders, r].sort((a, b) => a.atMs - b.atMs);
    return { ...r };
  },
  removeReminder: (id) => {
    const before = demoReminders.length;
    demoReminders = demoReminders.filter((r) => r.id !== id);
    return demoReminders.length !== before;
  },
  canScheduleExact: () => true,
  openExactAlarmSettings: () => true,
  requestNotifications: async () => true,
  // Firmware updates need the phone's Bluetooth, so the browser demo only says so.
  inspectFirmware: async () => {
    throw new Error('Firmware updates need the Android app.');
  },
  startFirmwareUpdate: () => false,
  cancelFirmwareUpdate: () => false,
  requestBluetooth: async () => {
    update({ bluetoothGranted: true, phase: snap.address ? 'connected' : 'unset' });
    return true;
  },
  onChange: (cb) => {
    changeListeners.add(cb);
    return () => changeListeners.delete(cb);
  },
  onScan: (cb) => {
    scanListeners.add(cb);
    return () => scanListeners.delete(cb);
  },
  onFirmware: () => () => {},
};

export const isDemo = true;
