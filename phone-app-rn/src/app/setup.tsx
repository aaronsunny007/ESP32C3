// First-run setup, one step per screen: Bluetooth, music access, finding and pairing the
// clip, the background setting. It starts at the first step that isn't done, and moves on
// by itself when Android reports a step done (e.g. coming back from a settings screen).
import { useEffect, useRef, useState } from 'react';
import { BackHandler, ScrollView, StyleSheet, Text, useWindowDimensions, View } from 'react-native';
import { useSafeAreaInsets } from 'react-native-safe-area-context';
import { router } from 'expo-router';
import { StatusBar } from 'expo-status-bar';
import { engine } from '../engine';
import type { ScanResult, Snapshot } from '../engine/types';
import { useSnapshot } from '../clip/useClip';
import { PandaStamp, type PandaPose } from '../ui/PandaStamp';
import { StitchProgress } from '../ui/StitchProgress';
import { Button, Icon } from '../ui/controls';
import { radius, space, type, useTheme } from '../theme';

const STEPS = ['welcome', 'bluetooth', 'music', 'find', 'background', 'done'] as const;
type Step = (typeof STEPS)[number];
const STEP_LABELS = ['Hello', 'Bluetooth', 'Music', 'Find clip', 'Background', 'Done'] as const;

function firstOpenStep(s: Snapshot): Step {
  if (!s.bluetoothGranted && !s.mediaGranted && !s.address) return 'welcome';
  if (!s.bluetoothGranted) return 'bluetooth';
  if (!s.mediaGranted) return 'music';
  if (!s.address) return 'find';
  return s.batteryUnrestricted ? 'done' : 'background';
}

function isDone(step: Step, s: Snapshot): boolean {
  switch (step) {
    case 'bluetooth':
      return s.bluetoothGranted;
    case 'music':
      return s.mediaGranted;
    case 'find':
      return !!s.address && s.phase === 'connected';
    case 'background':
      return s.batteryUnrestricted;
    default:
      return false;
  }
}

function Help({ children }: { children: React.ReactNode }) {
  const t = useTheme();
  return (
    <View style={[styles.help, { backgroundColor: t.c.surfaceContainer }]}>
      <Icon name="lightbulb-on-outline" size={20} color={t.c.onSurfaceVariant} />
      <Text style={[type.bodyMedium, styles.helpText, { color: t.c.onSurfaceVariant }]}>{children}</Text>
    </View>
  );
}

export default function Setup() {
  const t = useTheme();
  const insets = useSafeAreaInsets();
  const { width } = useWindowDimensions();
  const snap = useSnapshot();
  const [step, setStep] = useState<Step>(() => firstOpenStep(snap));
  const [scan, setScan] = useState<ScanResult | null>(null);
  const index = STEPS.indexOf(step);
  const next = () => setStep(STEPS[Math.min(index + 1, STEPS.length - 1)]);

  // Move on by itself once Android reports the step done.
  const advanced = useRef<Step | null>(null);
  useEffect(() => {
    if (!isDone(step, snap) || advanced.current === step) return;
    advanced.current = step;
    const id = setTimeout(next, step === 'find' ? 1400 : 500);
    return () => clearTimeout(id);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [step, snap]);

  useEffect(() => engine.onScan(setScan), []);
  useEffect(() => {
    if (step !== 'find') engine.stopScan();
  }, [step]);

  useEffect(() => {
    const sub = BackHandler.addEventListener('hardwareBackPress', () => {
      if (index === 0) return false;
      setStep(STEPS[index - 1]);
      return true;
    });
    return () => sub.remove();
  }, [index]);

  let pose: PandaPose = 'wave';
  let title = '';
  let body = '';
  let primary: { label: string; run: () => void; busy?: boolean } | null = null;
  let secondary: { label: string; run: () => void } | null = null;
  let help: React.ReactNode = null;

  switch (step) {
    case 'welcome':
      pose = 'wave';
      title = 'Hello! I’m your panda';
      body = 'I live on your bag clip and show the song playing on your phone. Let’s get me set up. It takes about two minutes.';
      primary = { label: 'Let’s start', run: next };
      break;
    case 'bluetooth':
      pose = 'look';
      title = 'Let me use Bluetooth';
      body = 'The clip and your phone talk over Bluetooth. Android will ask you to allow “Nearby devices”.';
      primary = snap.bluetoothGranted
        ? { label: 'Next', run: next }
        : { label: 'Allow Bluetooth', run: () => void engine.requestBluetooth() };
      if (!snap.bluetoothGranted) secondary = { label: 'Android didn’t ask? Open App info', run: () => engine.openAppInfo() };
      break;
    case 'music':
      pose = 'eat';
      title = 'Let me see what’s playing';
      body =
        'Android calls this “Notification access”. I only use it to read the song and to press play, pause and skip. I never read your notifications.';
      primary = snap.mediaGranted ? { label: 'Next', run: next } : { label: 'Open notification access', run: () => engine.openMusicAccess() };
      if (!snap.mediaGranted && snap.sdkInt >= 33) {
        help = 'Switch greyed out? Because the app was installed from a file, Android hides it at first. Open App info, tap ⋮ at the top right, then Allow restricted settings, and come back here.';
        secondary = { label: 'Open App info', run: () => engine.openAppInfo() };
      }
      break;
    case 'find': {
      const pairing = snap.phase === 'pairing';
      const connected = snap.phase === 'connected' && !!snap.address;
      if (connected) {
        pose = 'happy';
        title = 'Found you!';
        body = 'Your clip and phone are paired. They’ll find each other by themselves from now on.';
        primary = { label: 'Next', run: next };
      } else if (pairing || (snap.address && snap.phase === 'connecting')) {
        pose = 'look';
        title = 'Type the PIN';
        body = 'Your phone is asking for a PIN. Type the 6 digits shown on the clip’s screen.';
      } else if (snap.scanning) {
        pose = 'look';
        title = 'Looking for your clip…';
        body = 'Keep it close to the phone, with its screen on.';
        primary = { label: 'Searching…', run: () => {}, busy: true };
        secondary = { label: 'Stop', run: () => engine.stopScan() };
      } else {
        pose = 'doze';
        title = 'Wake up the clip';
        body = 'Switch the clip on, or tap it, so its screen shows “Set me up!”. Then search for it.';
        primary = { label: 'Find my clip', run: () => engine.startScan() };
        if (snap.address) secondary = { label: 'Skip for now', run: next };
        if (scan?.result === 'timeout') help = 'No clip found. Tap the clip so it wakes up, keep it close and search again.';
        else if (scan?.result === 'btoff') {
          help = 'Bluetooth is off.';
          secondary = { label: 'Turn on Bluetooth', run: () => engine.enableBluetooth() };
        } else if (scan?.result === 'location') {
          help = 'This Android version needs Location switched on to find Bluetooth devices.';
          secondary = { label: 'Open Location settings', run: () => engine.openLocationSettings() };
        } else if (scan?.result === 'failed') help = scan.detail ?? 'Search failed. Turn Bluetooth off and on, then try again.';
        else if (snap.phase === 'pairfail') help = 'Pairing didn’t finish. Search again and type the new PIN the clip shows.';
      }
      break;
    }
    case 'background':
      pose = 'doze';
      title = 'Let me keep working';
      body = 'So songs keep reaching the clip with the screen off, let the app run in the background. Android shows one question.';
      primary = snap.batteryUnrestricted ? { label: 'Next', run: next } : { label: 'Allow background', run: () => engine.openBatterySettings() };
      secondary = { label: 'Skip', run: next };
      break;
    case 'done':
      pose = 'happy';
      title = 'All set!';
      body = 'Play a song on your phone and watch me dance on the clip.';
      primary = { label: 'Show my clip', run: () => router.replace('/clip') };
      break;
  }

  const stampSize = Math.min(176, width * 0.42);

  return (
    <View style={[styles.fill, { backgroundColor: t.c.background, paddingTop: insets.top + space.lg, paddingBottom: insets.bottom + space.lg }]}>
      {/* Setup has no indigo bar: status bar icons follow the cloth colour. */}
      <StatusBar style={t.dark ? 'light' : 'dark'} />
      <View style={styles.progress}>
        <StitchProgress labels={STEP_LABELS} current={index} width={Math.min(width - space.xl * 2, 360)} />
      </View>
      <ScrollView contentContainerStyle={styles.body}>
        <PandaStamp pose={pose} size={stampSize} pressKey={`${step}:${pose}`} />
        <Text style={[type.headlineMedium, styles.center, { color: t.c.onSurface }]} accessibilityRole="header">
          {title}
        </Text>
        <Text style={[type.bodyLarge, styles.center, { color: t.c.onSurfaceVariant }]}>{body}</Text>
        {help ? <Help>{help}</Help> : null}
      </ScrollView>
      <View style={styles.actions}>
        {primary ? <Button label={primary.label} onPress={primary.run} busy={primary.busy} style={styles.wide} /> : null}
        {secondary ? <Button kind="text" label={secondary.label} onPress={secondary.run} /> : null}
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  fill: { flex: 1 },
  progress: { alignItems: 'center', paddingBottom: space.sm },
  body: { flexGrow: 1, alignItems: 'center', justifyContent: 'center', paddingHorizontal: space.xl, gap: space.lg },
  center: { textAlign: 'center', maxWidth: 420 },
  help: { flexDirection: 'row', gap: space.md, padding: space.lg, borderRadius: radius.lg, maxWidth: 420 },
  helpText: { flex: 1 },
  actions: { paddingHorizontal: space.xl, gap: space.sm, alignItems: 'center' },
  wide: { alignSelf: 'stretch' },
});
