// Reminder rules shared by the Reminders screen. The native side repeats the same clean-up
// (Reminders.kt), so what the screen shows is what the clip will show.

export const MAX_REMINDERS = 8;
export const TEXT_MAX = 24;          // the clip's font has room for about 24 characters
export const MIN_REPEAT_MIN = 5;

/** Plain ASCII only, no '|' (the clip splits its lines on it), at most TEXT_MAX characters. */
export function cleanText(input: string): string {
  const plain = input
    .normalize('NFD')
    .replace(/[\u0300-\u036f]/g, '')          // "Beyoncé" -> "Beyonce"
    .split('')
    .map((ch) => {
      const code = ch.charCodeAt(0);
      return code >= 32 && code <= 126 ? (ch === '|' ? ' ' : ch) : code === 10 || code === 13 ? ' ' : '?';
    })
    .join('');
  return plain.replace(/\s+/g, ' ').trim().slice(0, TEXT_MAX);
}

export const REPEAT_OPTIONS = [
  { value: 0, label: 'Once' },
  { value: 60, label: 'Every hour' },
  { value: 1440, label: 'Every day' },
] as const;

export function repeatLabel(repeatMin: number): string {
  if (repeatMin === 0) return 'Once';
  if (repeatMin === 60) return 'Every hour';
  if (repeatMin === 1440) return 'Every day';
  if (repeatMin % 1440 === 0) return `Every ${repeatMin / 1440} days`;
  if (repeatMin % 60 === 0) return `Every ${repeatMin / 60} hours`;
  return `Every ${repeatMin} min`;
}

export type WhenPreset = { label: string; atMs: number };

/** The quick choices for "when": a few minutes from now, or 9:00 tomorrow. */
export function whenPresets(now: number): WhenPreset[] {
  const tomorrow9 = new Date(now);
  tomorrow9.setDate(tomorrow9.getDate() + 1);
  tomorrow9.setHours(9, 0, 0, 0);
  return [
    { label: '5 min', atMs: now + 5 * 60_000 },
    { label: '15 min', atMs: now + 15 * 60_000 },
    { label: '1 hour', atMs: now + 60 * 60_000 },
    { label: 'Tomorrow 9:00', atMs: tomorrow9.getTime() },
  ];
}

const pad = (n: number) => String(n).padStart(2, '0');

/** "in 5 min", "Today 14:30", "Tomorrow 09:00" or "Mon 21 Dec 09:00". */
export function formatWhen(atMs: number, now: number): string {
  const diff = atMs - now;
  if (diff > 0 && diff < 60 * 60_000) return `in ${Math.max(1, Math.round(diff / 60_000))} min`;
  const at = new Date(atMs);
  const today = new Date(now);
  const time = `${pad(at.getHours())}:${pad(at.getMinutes())}`;
  const dayDiff = Math.round(
    (new Date(at.getFullYear(), at.getMonth(), at.getDate()).getTime() -
      new Date(today.getFullYear(), today.getMonth(), today.getDate()).getTime()) / 86_400_000,
  );
  if (dayDiff === 0) return `Today ${time}`;
  if (dayDiff === 1) return `Tomorrow ${time}`;
  return `${at.toLocaleDateString(undefined, { weekday: 'short', day: 'numeric', month: 'short' })} ${time}`;
}
