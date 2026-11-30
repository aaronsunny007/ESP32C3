// About: the details for the maker. Connection, firmware, battery voltage, permissions.
import Constants from 'expo-constants';
import { ScrollView, StyleSheet, Text, View } from 'react-native';
import { engine, isDemo } from '../../engine';
import { PHASE_LABEL, useClip } from '../../clip/useClip';
import { AppBar } from '../../ui/AppBar';
import { Icon, ListItem, SectionTitle } from '../../ui/controls';
import { PandaStamp } from '../../ui/PandaStamp';
import { space, type, useTheme } from '../../theme';

function Row({ label, value }: { label: string; value: string }) {
  const t = useTheme();
  return (
    <View style={styles.row} accessible accessibilityLabel={`${label}: ${value}`}>
      <Text style={[type.bodyMedium, styles.rowLabel, { color: t.c.onSurfaceVariant }]}>{label}</Text>
      <Text style={[type.bodyMedium, styles.rowValue, { color: t.c.onSurface }]} selectable>
        {value}
      </Text>
    </View>
  );
}

export default function AboutScreen() {
  const t = useTheme();
  const { snap, status } = useClip();
  const ok = (v: boolean) => (v ? 'Allowed' : 'Not allowed');
  const volts = status?.millivolts ? `${(status.millivolts / 1000).toFixed(2)} V` : '—';
  const appVersion = `${Constants.expoConfig?.version ?? '?'}${isDemo ? ' (demo, sample data)' : ''}`;

  return (
    <View style={[styles.fill, { backgroundColor: t.c.background }]}>
      <AppBar title="About" />
      <ScrollView contentContainerStyle={styles.content}>
        <View style={styles.hello}>
          <PandaStamp pose="eat" size={72} accessibilityLabel="The panda eating bamboo" />
          <Text style={[type.bodyMedium, styles.helloText, { color: t.c.onSurfaceVariant }]}>
            Made by hand for Kusuma. The panda here is the same one that lives on the clip.
          </Text>
        </View>

        <SectionTitle>The clip</SectionTitle>
        <Row
          label="Connection"
          value={PHASE_LABEL[snap.phase].label === snap.stateText ? snap.stateText : `${PHASE_LABEL[snap.phase].label} (${snap.stateText})`}
        />
        <Row label="Bluetooth address" value={snap.address ?? 'Not paired'} />
        <Row label="Firmware" value={status?.firmware ? `${status.firmware}${status.mode ? ` · ${status.mode}` : ''}` : '—'} />
        <Row
          label="Battery"
          value={status ? (status.battery >= 0 ? `${status.battery}% · ${volts}` : `not fitted · ${volts}`) : '—'}
        />
        <Row label="Power" value={status ? (status.onUsb ? 'USB' : 'Battery') : '—'} />

        <SectionTitle>This phone</SectionTitle>
        <Row label="Bluetooth" value={ok(snap.bluetoothGranted)} />
        <Row label="Notification access" value={`${ok(snap.mediaGranted)}${snap.mediaGranted ? (snap.listenerRunning ? ', running' : ', not running') : ''}`} />
        <Row label="Background" value={snap.batteryUnrestricted ? 'Unrestricted' : 'Optimised by Android'} />
        <Row label="Android" value={`API ${snap.sdkInt}`} />
        <Row label="App" value={appVersion} />

        <View style={styles.links}>
          <ListItem icon="music-note-outline" title="Notification access" detail="Lets the app see the song" onPress={() => engine.openMusicAccess()} trailing={<Icon name="open-in-new" size={20} color={t.c.onSurfaceVariant} />} />
          <ListItem icon="cellphone-cog" title="App info" detail="Where “Allow restricted settings” lives" onPress={() => engine.openAppInfo()} trailing={<Icon name="open-in-new" size={20} color={t.c.onSurfaceVariant} />} />
          <ListItem icon="github" title="Project page" detail="github.com/aaronsunny007/esp32c3" onPress={() => engine.openUrl('https://github.com/aaronsunny007/esp32c3')} trailing={<Icon name="open-in-new" size={20} color={t.c.onSurfaceVariant} />} />
        </View>
      </ScrollView>
    </View>
  );
}

const styles = StyleSheet.create({
  fill: { flex: 1 },
  content: { paddingBottom: 48 },
  hello: { flexDirection: 'row', alignItems: 'center', gap: space.lg, padding: space.lg },
  helloText: { flex: 1 },
  row: { flexDirection: 'row', gap: space.lg, paddingHorizontal: space.lg, paddingVertical: 10, minHeight: 44, alignItems: 'baseline' },
  rowLabel: { width: 132 },
  rowValue: { flex: 1, fontVariant: ['tabular-nums'] },
  links: { paddingTop: space.lg },
});
