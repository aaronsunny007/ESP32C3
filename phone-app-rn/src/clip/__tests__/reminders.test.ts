import { cleanText, formatWhen, repeatLabel, whenPresets, TEXT_MAX } from '../reminders';

describe('cleanText', () => {
  it('keeps plain text and trims it', () => {
    expect(cleanText('  Drink water  ')).toBe('Drink water');
  });

  it('drops accents so the clip font can show it', () => {
    expect(cleanText('Beyoncé')).toBe('Beyonce');
  });

  it('turns characters the clip cannot show into ?', () => {
    expect(cleanText('Chai ☕')).toBe('Chai ?');
  });

  it('never lets the clip-line separator through', () => {
    expect(cleanText('a|b')).toBe('a b');
  });

  it('cuts to the clip length', () => {
    expect(cleanText('x'.repeat(40))).toHaveLength(TEXT_MAX);
  });
});

describe('repeatLabel', () => {
  it('names the common gaps', () => {
    expect(repeatLabel(0)).toBe('Once');
    expect(repeatLabel(60)).toBe('Every hour');
    expect(repeatLabel(1440)).toBe('Every day');
    expect(repeatLabel(90)).toBe('Every 90 min');
    expect(repeatLabel(2880)).toBe('Every 2 days');
  });
});

describe('whenPresets', () => {
  it('offers a few minutes ahead and 9:00 tomorrow', () => {
    const now = new Date(2026, 11, 18, 10, 0, 0).getTime();
    const presets = whenPresets(now);
    expect(presets.map((p) => p.label)).toEqual(['5 min', '15 min', '1 hour', 'Tomorrow 9:00']);
    expect(presets[0].atMs - now).toBe(5 * 60_000);
    const tomorrow = new Date(presets[3].atMs);
    expect([tomorrow.getDate(), tomorrow.getHours(), tomorrow.getMinutes()]).toEqual([19, 9, 0]);
  });
});

describe('formatWhen', () => {
  const now = new Date(2026, 11, 18, 10, 0, 0).getTime();
  it('counts minutes for the next hour', () => {
    expect(formatWhen(now + 5 * 60_000, now)).toBe('in 5 min');
  });
  it('says today and tomorrow with the time', () => {
    expect(formatWhen(new Date(2026, 11, 18, 14, 30).getTime(), now)).toBe('Today 14:30');
    expect(formatWhen(new Date(2026, 11, 19, 9, 5).getTime(), now)).toBe('Tomorrow 09:05');
  });
});
