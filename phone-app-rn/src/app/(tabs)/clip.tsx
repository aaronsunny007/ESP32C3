// Clip: the clip as it is right now, whether it's connected, its battery, and Ring my clip.
import { useCallback, useMemo } from 'react';
import { ScrollView, StyleSheet, Text, useWindowDimensions, View } from 'react-native';
import * as Haptics from 'expo-haptics';
import Animated, { useAnimatedStyle, useDerivedValue, withTiming } from 'react-native-reanimated';
import { engine } from '../../engine';
import type { Snapshot } from '../../engine/types';
import { PHASE_LABEL, useClip } from '../../clip/useClip';
import { describePreview, setRinging, usePreviewState, useRinging } from '../../clip/preview';
import type { ClipStatus } from '../../clip/protocol';
import { AppBar } from '../../ui/AppBar';
import { ClipPreview } from '../../ui/ClipPreview';
import { PandaStamp, type PandaPose } from '../../ui/PandaStamp';
import { Button, Fab, Icon, StatusChip, type IconName } from '../../ui/controls';
import { Snackbar, useSnackbar } from '../../ui/feedback';
import { space, type, useTheme } from '../../theme';

type Caption = { pose: PandaPose; title: string; body: string; action?: { label: string; run: () => void } };

function caption(snap: Snapshot): Caption {
  const c = baseCaption(snap);
  // Connected, but the clip's tap pad couldn't be switched on: say so, the song still plays.
  if (snap.phase === 'connected' && !snap.tapsAvailable) {
    return { ...c, body: `${c.body ? c.body + ' ' : ''}Taps aren’t available on this clip’s firmware, so its tap pad won’t skip songs.` };
  }
  return c;
}

function baseCaption(snap: Snapshot): Caption {
  switch (snap.phase) {
    case 'connected':
      if (snap.hasTrack && snap.title) {
        const by = [snap.artist, snap.app ? `from ${snap.app}` : ''].filter(Boolean).join(' · ');
        return { pose: snap.playing ? 'happy' : 'rest', title: snap.playing ? snap.title : `Paused: ${snap.title}`, body: by };
      }
      return { pose: 'wave', title: 'Waiting for a song', body: 'Play something on your phone and it shows up on the clip.' };
    case 'pairing':
      return { pose: 'look', title: 'Type the PIN', body: 'Your phone is asking for the 6-digit PIN shown on the clip.' };
    case 'connecting':
      return { pose: 'look', title: 'Saying hello…', body: 'The clip is awake. Connecting now.' };
    case 'btoff':
      return {
        pose: 'rest',
        title: 'Bluetooth is off',
        body: 'The clip talks to your phone over Bluetooth.',
        action: { label: 'Turn on Bluetooth', run: () => engine.enableBluetooth() },
      };
    case 'pairfail':
      return {
        pose: 'rest',
        title: 'Pairing didn’t finish',
        body: 'Tap the clip to wake it, then pair again. The clip shows a new PIN.',
        action: { label: 'Pair again', run: () => engine.startScan() },
      };
    case 'error':
      return { pose: 'rest', title: 'Can’t reach the clip', body: snap.stateText };
    case 'noperm':
      return {
        pose: 'rest',
        title: 'Bluetooth permission is off',
        body: 'Allow it so the app can talk to the clip.',
        action: { label: 'Allow Bluetooth', run: () => void engine.requestBluetooth() },
      };
    default:
      return { pose: 'sleep', title: 'Your panda is napping', body: 'Tap the clip to wake it. It finds your phone by itself.' };
  }
}

function batteryLine(st: ClipStatus | null): { icon: IconName; text: string } | null {
  if (!st) return null;
  if (st.onUsb) return { icon: 'battery-charging', text: st.battery >= 0 ? `Charging · ${st.battery}%` : 'On USB power' };
  if (st.battery < 0) return { icon: 'battery-unknown', text: 'Battery not fitted yet' };
  const level = Math.max(10, Math.round(st.battery / 10) * 10);
  return { icon: (level >= 100 ? 'battery' : `battery-${level}`) as IconName, text: `Battery ${st.battery}%` };
}

export default function ClipScreen() {
  const t = useTheme();
  const { width } = useWindowDimensions();
  const { snap, settings, status, connected } = useClip();
  const ringing = useRinging();
  const preview = usePreviewState(snap, settings, status, ringing);
  const snack = useSnackbar();
  const chip = PHASE_LABEL[snap.phase];
  const cap = caption(snap);
  const battery = batteryLine(status);
  const previewWidth = Math.min((width - space.lg * 2) * 0.86, 400);

  const ring = useCallback(() => {
    if (ringing !== null) {
      engine.ring(false);
      setRinging(false);
      return;
    }
    if (!engine.ring(true)) {
      snack.show('The clip is asleep. Tap it to wake it, then ring.');
      return;
    }
    void Haptics.impactAsync(Haptics.ImpactFeedbackStyle.Medium);
    setRinging(true);
  }, [ringing, snack]);

  // While ringing, everything but the clip and the Stop button steps back.
  const dim = useDerivedValue(() => withTiming(ringing !== null ? 0.28 : 1, { duration: 240 }), [ringing]);
  const dimStyle = useAnimatedStyle(() => ({ opacity: dim.value }));
  const label = useMemo(() => describePreview(preview, snap), [preview, snap]);

  return (
    <View style={[styles.fill, { backgroundColor: t.c.background }]}>
      <AppBar title="My petPanda" />
      <ScrollView contentContainerStyle={styles.content}>
        <Animated.View style={dimStyle}>
          <StatusChip label={chip.label} tone={chip.tone} />
        </Animated.View>

        <View style={styles.hero}>
          <ClipPreview state={preview} width={previewWidth} accessibilityLabel={label} />
        </View>

        <Animated.View style={[styles.stack, dimStyle]}>
          <View style={styles.caption}>
            <PandaStamp pose={cap.pose} size={64} pressKey={snap.phase} />
            <View style={styles.captionText}>
              <Text style={[type.titleLarge, { color: t.c.onSurface }]} numberOfLines={2}>
                {cap.title}
              </Text>
              {cap.body ? (
                <Text style={[type.bodyMedium, { color: t.c.onSurfaceVariant }]} numberOfLines={3}>
                  {cap.body}
                </Text>
              ) : null}
            </View>
          </View>
          {cap.action ? <Button kind="tonal" label={cap.action.label} onPress={cap.action.run} style={styles.action} /> : null}

          {connected && (battery || status?.firmware) ? (
            <View style={styles.facts}>
              {battery ? (
                <View style={styles.fact} accessible accessibilityLabel={battery.text}>
                  <Icon name={battery.icon} size={22} color={t.c.onSurfaceVariant} />
                  <Text style={[type.bodyMedium, { color: t.c.onSurface }]}>{battery.text}</Text>
                </View>
              ) : null}
              {status?.firmware ? (
                <View style={styles.fact} accessible accessibilityLabel={`Firmware ${status.firmware}`}>
                  <Icon name="chip" size={22} color={t.c.onSurfaceVariant} />
                  <Text style={[type.bodyMedium, { color: t.c.onSurface }]}>Firmware {status.firmware}</Text>
                </View>
              ) : null}
            </View>
          ) : null}
        </Animated.View>
      </ScrollView>

      <View style={styles.fab} pointerEvents="box-none">
        <Fab
          label={ringing !== null ? 'Stop ringing' : 'Ring my clip'}
          icon={ringing !== null ? 'bell-off' : 'bell-ring'}
          tone={ringing !== null ? 'madder' : 'primary'}
          struck={!connected && ringing === null}
          onPress={ring}
          accessibilityHint="The clip plays a loud tune for 20 seconds. A tap on the clip stops it too."
        />
      </View>
      <Snackbar text={snack.msg} id={snack.id} bottom={88} />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: { flex: 1 },
  content: { padding: space.lg, paddingBottom: 120, gap: space.lg },
  hero: { alignItems: 'center', paddingVertical: space.sm },
  stack: { gap: space.lg },
  caption: { flexDirection: 'row', alignItems: 'center', gap: space.lg },
  captionText: { flex: 1, gap: 2 },
  action: { alignSelf: 'flex-start' },
  facts: { flexDirection: 'row', flexWrap: 'wrap', columnGap: space.xl, rowGap: space.sm, paddingLeft: 80 },
  fact: { flexDirection: 'row', alignItems: 'center', gap: space.sm, minHeight: 32 },
  fab: { position: 'absolute', right: space.lg, bottom: space.lg },
});
