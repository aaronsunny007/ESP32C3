import { formatSettings, parseSettings, parseStatus, sameSettings, screenName } from '../protocol';

describe('settings', () => {
  test('round trip with sound', () => {
    const text = 'brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2';
    expect(formatSettings(parseSettings(text)!)).toBe(text);
  });

  test('older clips without sound never get sound= sent', () => {
    const s = parseSettings('brightness=120;dim=0;sleep=0;scroll=5;art=0')!;
    expect(s.sound).toBeNull();
    expect(formatSettings(s)).toBe('brightness=120;dim=0;sleep=0;scroll=5;art=0');
  });

  test('out-of-range values are clamped like the old app', () => {
    const s = parseSettings('brightness=0;dim=99999;sleep=-3;scroll=9;art=1;sound=7')!;
    expect(formatSettings(s)).toBe('brightness=1;dim=3600;sleep=0;scroll=5;art=1;sound=2');
  });

  test('null and comparison', () => {
    expect(parseSettings(null)).toBeNull();
    expect(sameSettings(parseSettings('brightness=5'), parseSettings('brightness=5;art=1'))).toBe(true);
  });
});

describe('status', () => {
  test('parses the firmware statusText()', () => {
    const s = parseStatus('fw=3.2.0\nmode=ble\nbat=80\nmv=3950\nusb=1\napp=1\nplaying=1\ntitle=A=B\nartist=x\nnext=')!;
    expect(s).toEqual({ firmware: '3.2.0', mode: 'ble', battery: 80, millivolts: 3950, onUsb: true, appLinked: true, oled: null });
  });

  test('no battery fitted', () => {
    expect(parseStatus('fw=3.2.0\nbat=-1\nmv=0\nusb=0')!.battery).toBe(-1);
    expect(parseStatus('fw=3.2.0\nbat=-1\nmv=0')!.millivolts).toBeNull();
  });

  test('reads which screen the clip has (firmware 3.5.0 and newer)', () => {
    expect(parseStatus('fw=3.5.0\nmode=ble\noled=sh1106')!.oled).toBe('sh1106');
    expect(parseStatus('fw=3.5.0\noled=ssd1306\n')!.oled).toBe('ssd1306');
    expect(parseStatus('fw=3.4.0\nmode=ble')!.oled).toBeNull();
  });

  test('names the screen for the user', () => {
    expect(screenName('ssd1306')).toBe('0.96-inch screen');
    expect(screenName('sh1106')).toBe('1.3-inch screen');
    expect(screenName(null)).toBeNull();
  });
});
