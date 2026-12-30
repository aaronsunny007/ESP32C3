// Settings: the clip's own settings (saved on the clip), then the phone side.
import { useEffect, useRef, useState } from 'react';
import { ScrollView, StyleSheet, Switch, Text, View } from 'react-native';
import Slider from '@react-native-community/slider';
import * as DocumentPicker from 'expo-document-picker';
import { engine } from '../../engine';
import type { FirmwareInfo } from '../../engine/types';
import { useClip } from '../../clip/useClip';
import { progressLabel, RUNNING, useFirmwareUpdate } from '../../clip/firmware';
import { DEFAULT_SETTINGS, formatSettings, sameSettings, screenName, type ClipSettings } from '../../clip/protocol';
import { AppBar } from '../../ui/AppBar';
import { Button, ChoiceChips, Icon, ListItem, SectionTitle, Segmented } from '../../ui/controls';
import { ConfirmDialog, Snackbar, useSnackbar } from '../../ui/feedback';
import { space, type, useTheme } from '../../theme';

function withCurrent(options: { value: number; label: string }[], v: number, unit: string) {
  return options.some((o) => o.value === v) ? options : [...options, { value: v, label: `${v} ${unit}` }];
}

const DIM = [
  { value: 0, label: 'Never' },
  { value: 8, label: '8 s' },
  { value: 30, label: '30 s' },
  { value: 60, label: '1 min' },
  { value: 300, label: '5 min' },
];
const SLEEP = [
  { value: 0, label: 'Never' },
  { value: 2, label: '2 min' },
  { value: 5, label: '5 min' },
  { value: 15, label: '15 min' },
  { value: 60, label: '1 hour' },
];
const SCROLL = [1, 2, 3, 4, 5].map((v) => ({ value: v, label: String(v) }));
const SOUND = [
  { value: 0 as const, label: 'Off' },
  { value: 1 as const, label: 'Low' },
  { value: 2 as const, label: 'High' },
];

function Field({ label, help, children }: { label: string; help?: string; children?: React.ReactNode }) {
  const t = useTheme();
  return (
    <View style={styles.field}>
      <Text style={[type.titleMedium, { color: t.c.onSurface }]}>{label}</Text>
      {help ? <Text style={[type.bodySmall, { color: t.c.onSurfaceVariant }]}>{help}</Text> : null}
      {children}
    </View>
  );
}

export default function SettingsScreen() {
  const t = useTheme();
  const { snap, settings, status, connected } = useClip();
  const [draft, setDraft] = useState<ClipSettings>(settings ?? DEFAULT_SETTINGS);
  const [saving, setSaving] = useState(false);
  const [forgetOpen, setForgetOpen] = useState(false);
  const firmware = useFirmwareUpdate();
  const [chosen, setChosen] = useState<{ uri: string; info: FirmwareInfo } | null>(null);
  const updating = RUNNING.includes(firmware.state);
  const snack = useSnackbar();
  const pendingRef = useRef<string | null>(null);
  const timeoutRef = useRef<ReturnType<typeof setTimeout> | undefined>(undefined);

  // New values from the clip (first read, or the read-back after saving).
  useEffect(() => {
    if (!settings) return;
    if (pendingRef.current) {
      if (formatSettings(settings) === pendingRef.current) {
        pendingRef.current = null;
        clearTimeout(timeoutRef.current);
        setSaving(false);
        snack.show('Saved on the clip.');
      }
      return;
    }
    setDraft(settings);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [snap.settings]);

  useEffect(() => () => clearTimeout(timeoutRef.current), []);

  const dirty = !!settings && !sameSettings(draft, settings);
  const set = <K extends keyof ClipSettings>(k: K, v: ClipSettings[K]) => setDraft((d) => ({ ...d, [k]: v }));

  const save = () => {
    const text = formatSettings(draft);
    if (!engine.saveSettings(text)) {
      snack.show('The clip is asleep. Tap it to wake it, then save.');
      return;
    }
    pendingRef.current = text;
    setSaving(true);
    timeoutRef.current = setTimeout(() => {
      pendingRef.current = null;
      setSaving(false);
      snack.show('The clip didn’t answer. Is it awake? Try again.');
    }, 6000);
  };

  const off = !connected || !settings;

  useEffect(() => {
    if (firmware.state === 'done') snack.show('Firmware updated. The clip is restarting.');
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [firmware.state]);

  // The file picker, then a check of the file, then a confirmation. Nothing is sent until "Install".
  const chooseFirmware = async () => {
    if (!connected) return snack.show('Tap the clip to wake it, then try again.');
    if (status && status.battery >= 0 && status.battery < 25 && !status.onUsb) {
      return snack.show('Charge the clip above 25% first.');
    }
    const res = await DocumentPicker.getDocumentAsync({ type: '*/*', copyToCacheDirectory: true, multiple: false });
    if (res.canceled || !res.assets?.[0]) return;
    const uri = res.assets[0].uri;
    try {
      const info = await engine.inspectFirmware(uri);
      if (status?.oled && info.oled !== status.oled) {
        return snack.show(`That file is for the ${screenName(info.oled)}. Your clip has the ${screenName(status.oled)}.`);
      }
      setChosen({ uri, info });
    } catch (e) {
      snack.show(e instanceof Error ? e.message : 'That file can’t be read.');
    }
  };

  const installedText = status?.firmware
    ? `Version ${status.firmware}${screenName(status.oled) ? `, ${screenName(status.oled)}` : ''}`
    : 'Connect to the clip to see its version.';
  const pct = firmware.total > 0 ? Math.min(100, Math.round((firmware.sent / firmware.total) * 100)) : 0;

  return (
    <View style={[styles.fill, { backgroundColor: t.c.background }]}>
      <AppBar title="Settings" />
      <ScrollView contentContainerStyle={styles.content}>
        <SectionTitle>On the clip</SectionTitle>
        {off ? (
          <View style={[styles.note, { backgroundColor: t.c.surfaceContainer }]}>
            <Icon name="sleep" size={20} color={t.c.onSurfaceVariant} />
            <Text style={[type.bodyMedium, styles.noteText, { color: t.c.onSurfaceVariant }]}>
              {connected ? 'Reading the clip’s settings…' : 'Tap the clip to wake it. Its settings show up here once it’s connected.'}
            </Text>
          </View>
        ) : null}

        <Field label="Brightness" help={`${Math.round((draft.brightness / 255) * 100)}%`}>
          <Slider
            minimumValue={1}
            maximumValue={255}
            step={1}
            value={draft.brightness}
            onValueChange={(v) => set('brightness', v)}
            disabled={off}
            minimumTrackTintColor={t.c.primary}
            maximumTrackTintColor={t.c.outlineVariant}
            thumbTintColor={t.c.primary}
            accessibilityLabel="Brightness"
            style={styles.slider}
          />
        </Field>

        <Field label="Title scroll speed" help="How fast long song titles slide across. 1 is slow, 5 is fast.">
          <Segmented label="Title scroll speed" options={SCROLL} value={draft.scroll} onChange={(v) => set('scroll', v)} disabled={off} />
        </Field>

        <Field label="Dim the panda after" help="When nothing is happening on the clip.">
          <ChoiceChips label="Dim the panda after" options={withCurrent(DIM, draft.dim, 's')} value={draft.dim} onChange={(v) => set('dim', v)} disabled={off} />
        </Field>

        <Field label="Sleep when nothing plays for" help="The clip sleeps to save its battery. A tap wakes it.">
          <ChoiceChips label="Sleep when nothing plays for" options={withCurrent(SLEEP, draft.sleep, 'min')} value={draft.sleep} onChange={(v) => set('sleep', v)} disabled={off} />
        </Field>

        <View style={styles.switchRow}>
          <View style={styles.switchText}>
            <Text style={[type.titleMedium, { color: t.c.onSurface }]}>Show album art</Text>
            <Text style={[type.bodySmall, { color: t.c.onSurfaceVariant }]}>A tiny black-and-white cover next to the title.</Text>
          </View>
          <Switch
            value={draft.art}
            onValueChange={(v) => set('art', v)}
            disabled={off}
            trackColor={{ true: t.c.primary, false: t.c.surfaceHigh }}
            thumbColor={draft.art ? t.c.onPrimary : t.c.outline}
            accessibilityLabel="Show album art"
          />
        </View>

        {draft.sound !== null ? (
          <Field label="Sound" help="Taps, the birthday tune and game sounds. Ring my clip is always loud.">
            <Segmented label="Sound" options={SOUND} value={draft.sound} onChange={(v) => set('sound', v)} disabled={off} />
          </Field>
        ) : null}

        <View style={styles.saveRow}>
          <Button
            label={saving ? 'Saving…' : 'Save on the clip'}
            icon="content-save-outline"
            onPress={save}
            disabled={off || !dirty}
            busy={saving}
          />
          {dirty && !saving ? (
            <Button kind="text" label="Undo changes" onPress={() => settings && setDraft(settings)} />
          ) : null}
        </View>

        <SectionTitle>Clip firmware</SectionTitle>
        <Field label="Installed" help={installedText} />
        <ListItem
          icon="file-download-outline"
          title="Install a firmware file"
          detail="Pick the .bin file you downloaded. The clip must be awake and near the phone. The app stays open until it says done."
          onPress={() => (updating ? snack.show('An update is already running.') : chooseFirmware())}
        />
        <ListItem
          icon="cloud-download-outline"
          title="Get the latest firmware"
          detail="Opens the newest firmware file on GitHub."
          onPress={() => engine.openUrl('https://github.com/aaronsunny007/ESP32C3/releases/tag/firmware-latest')}
        />
        {firmware.state !== 'idle' ? (
          <View style={[styles.note, { backgroundColor: t.c.surfaceContainer }]} accessibilityLiveRegion="polite">
            <View style={styles.noteText}>
              <Text style={[type.bodyMedium, { color: t.c.onSurface }]}>{progressLabel(firmware)}</Text>
              {firmware.state === 'sending' ? (
                <View
                  accessible
                  accessibilityRole="progressbar"
                  accessibilityValue={{ min: 0, max: 100, now: pct }}
                  style={[styles.bar, { backgroundColor: t.c.surfaceHigh }]}
                >
                  <View style={{ width: `${pct}%`, height: 6, borderRadius: 3, backgroundColor: t.c.primary }} />
                </View>
              ) : null}
            </View>
            {updating ? <Button kind="text" label="Cancel" onPress={() => engine.cancelFirmwareUpdate()} /> : null}
          </View>
        ) : null}

        <SectionTitle>On this phone</SectionTitle>
        <ListItem
          icon="battery-heart-variant"
          title="Keep running in the background"
          detail={
            snap.batteryUnrestricted
              ? 'On. The clip keeps getting songs with the screen off.'
              : 'Recommended, so songs keep reaching the clip with the screen off.'
          }
          onPress={() => engine.openBatterySettings()}
          trailing={<Icon name={snap.batteryUnrestricted ? 'check-circle' : 'chevron-right'} size={22} color={snap.batteryUnrestricted ? t.c.connected : t.c.onSurfaceVariant} />}
        />
        <ListItem icon="link-variant-off" title="Forget this clip" detail="To pair a different clip." onPress={() => setForgetOpen(true)} danger />
      </ScrollView>

      <ConfirmDialog
        visible={forgetOpen}
        title="Forget this clip?"
        body="The app stops talking to it. To pair it again later, also remove BagClip under Settings › Bluetooth on your phone."
        confirm="Forget"
        danger
        onCancel={() => setForgetOpen(false)}
        onConfirm={() => {
          setForgetOpen(false);
          engine.forget();
        }}
      />
      <ConfirmDialog
        visible={!!chosen}
        title={chosen ? `Install firmware ${chosen.info.version}?` : ''}
        body={
          chosen
            ? `For the ${screenName(chosen.info.oled)} clip. Keep the clip near the phone and charged. It takes about a minute, then it restarts. Your settings and reminders stay.`
            : ''
        }
        confirm="Install"
        onCancel={() => setChosen(null)}
        onConfirm={() => {
          const pick = chosen;
          setChosen(null);
          if (pick && !engine.startFirmwareUpdate(pick.uri)) snack.show('Can’t start the update right now.');
        }}
      />
      <Snackbar text={snack.msg} id={snack.id} bottom={16} />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: { flex: 1 },
  content: { paddingBottom: 48 },
  field: { paddingHorizontal: space.lg, paddingVertical: space.md, gap: space.sm },
  slider: { height: 48, marginHorizontal: -8 },
  note: { flexDirection: 'row', gap: space.md, alignItems: 'center', marginHorizontal: space.lg, marginBottom: space.sm, padding: space.md, borderRadius: 12 },
  noteText: { flex: 1 },
  switchRow: { flexDirection: 'row', alignItems: 'center', gap: space.lg, paddingHorizontal: space.lg, paddingVertical: space.md, minHeight: 64 },
  switchText: { flex: 1, gap: 2 },
  saveRow: { flexDirection: 'row', flexWrap: 'wrap', alignItems: 'center', gap: space.sm, paddingHorizontal: space.lg, paddingTop: space.lg },
  bar: { height: 6, borderRadius: 3, overflow: 'hidden', marginTop: space.sm },
});
