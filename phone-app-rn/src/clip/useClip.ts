// The app's one source of truth: the engine's latest snapshot, plus what the screens
// derive from it. Every screen calls useClip(); the engine pushes changes as events.
import { useEffect, useMemo, useState } from 'react';
import { AppState } from 'react-native';
import { engine } from '../engine';
import type { Phase, Snapshot } from '../engine/types';
import { parseSettings, parseStatus } from './protocol';

let latest: Snapshot = engine.getSnapshot();
const subscribers = new Set<(s: Snapshot) => void>();
engine.onChange((s) => {
  latest = s;
  subscribers.forEach((cb) => cb(s));
});

export function useSnapshot(): Snapshot {
  const [snap, setSnap] = useState(latest);
  useEffect(() => {
    subscribers.add(setSnap);
    setSnap(latest);
    // Coming back from Android settings (permissions, music access): re-read.
    const sub = AppState.addEventListener('change', (st) => {
      if (st === 'active') engine.refresh();
    });
    return () => {
      subscribers.delete(setSnap);
      sub.remove();
    };
  }, []);
  return snap;
}

export type Tone = 'connected' | 'neutral' | 'busy' | 'attention' | 'problem';

export const PHASE_LABEL: Record<Phase, { label: string; tone: Tone }> = {
  unset: { label: 'Not set up', tone: 'neutral' },
  noperm: { label: 'Needs Bluetooth', tone: 'problem' },
  btoff: { label: 'Bluetooth is off', tone: 'problem' },
  searching: { label: 'Asleep or away', tone: 'neutral' },
  asleep: { label: 'Asleep or away', tone: 'neutral' },
  connecting: { label: 'Connecting', tone: 'busy' },
  pairing: { label: 'Type the PIN', tone: 'attention' },
  pairfail: { label: 'Pairing failed', tone: 'problem' },
  connected: { label: 'Connected', tone: 'connected' },
  error: { label: "Can't connect", tone: 'problem' },
};

export function needsSetup(s: Snapshot): boolean {
  return !s.bluetoothGranted || !s.mediaGranted || !s.address;
}

export function useClip() {
  const snap = useSnapshot();
  const settings = useMemo(() => parseSettings(snap.settings), [snap.settings]);
  const status = useMemo(() => parseStatus(snap.status), [snap.status]);
  return { snap, settings, status, connected: snap.phase === 'connected' };
}
