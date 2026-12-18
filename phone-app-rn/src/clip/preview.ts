// Builds what the clip shows from the phone's side: the same inputs the firmware gets
// over Bluetooth, so the preview follows the clip without asking it for its screen.
import { useEffect, useMemo, useRef, useState } from 'react';
import type { Snapshot } from '../engine/types';
import { decodeBase64 } from '../oled/base64';
import { clipText, type PreviewState } from '../oled/screens';
import type { ClipSettings, ClipStatus } from './protocol';

// ---- Ring my clip: 20 s on the clip, shared by every screen ----
let ringingSince: number | null = null;
const ringSubs = new Set<(v: number | null) => void>();
let ringTimer: ReturnType<typeof setTimeout> | undefined;
export const RING_MS = 20_000;

export function setRinging(on: boolean) {
  clearTimeout(ringTimer);
  ringingSince = on ? Date.now() : null;
  if (on) ringTimer = setTimeout(() => setRinging(false), RING_MS);
  ringSubs.forEach((cb) => cb(ringingSince));
}

export function useRinging(): number | null {
  const [v, setV] = useState(ringingSince);
  useEffect(() => {
    ringSubs.add(setV);
    return () => {
      ringSubs.delete(setV);
    };
  }, []);
  return v;
}

/** null when the clip's screen is off or unknown (asleep, out of range, Bluetooth off). */
export function usePreviewState(
  snap: Snapshot,
  settings: ClipSettings | null,
  status: ClipStatus | null,
  ringing: number | null,
): PreviewState | null {
  const track = `${snap.title}\u0000${snap.artist}`;
  const trackSince = useRef(Date.now());
  const lastTrack = useRef(track);
  const lastPlayingAt = useRef(0);
  if (track !== lastTrack.current) {
    lastTrack.current = track;
    trackSince.current = Date.now();
  }
  if (snap.playing) lastPlayingAt.current = Date.now();

  const art = useMemo(() => (snap.art ? decodeBase64(snap.art) : null), [snap.art]);

  const awake = snap.phase === 'connected' || snap.phase === 'pairing' || snap.phase === 'connecting';
  if (!awake && snap.address) return null;

  const linked = snap.phase === 'connected';
  return {
    title: clipText(snap.title),
    artist: clipText(snap.artist),
    next: clipText(snap.next),
    hasTrack: linked && snap.hasTrack,
    playing: linked && snap.hasTrack && snap.playing,
    posMs: snap.posMs,
    stampMs: snap.stampMs,
    durMs: snap.durMs,
    trackSince: trackSince.current,
    lastPlayingAt: lastPlayingAt.current,
    art: art && art.length === 128 ? art : null,
    showArt: settings?.art ?? true,
    scrollSpeed: settings?.scroll ?? 3,
    connected: linked || snap.phase === 'pairing' || snap.phase === 'connecting',
    appLinked: linked,
    everPaired: !!snap.address,
    battery: status?.battery ?? -1,
    onUsb: status?.onUsb ?? false,
    ringingSince: linked ? ringing : null,
    pairing: snap.phase === 'pairing',
    dimmed: false,
  };
}

export function describePreview(s: PreviewState | null, snap: Snapshot): string {
  if (!s) return 'The clip’s screen is off.';
  if (s.ringingSince !== null) return 'The clip is ringing and shows: Here I am!';
  if (s.hasTrack && snap.title) {
    return `The clip shows ${snap.title}${snap.artist ? ` by ${snap.artist}` : ''}, ${s.playing ? 'playing' : 'paused'}.`;
  }
  return 'The clip shows the panda.';
}
