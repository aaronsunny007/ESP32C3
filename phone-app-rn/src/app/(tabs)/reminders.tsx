// Reminders: messages the phone and the clip remind you of at a set time. The list is kept
// on the phone and copied to the clip, so the clip still beeps when the phone is away.
import { useEffect, useMemo, useState } from 'react';
import { ScrollView, StyleSheet, Switch, Text, TextInput, View } from 'react-native';
import { engine } from '../../engine';
import type { Reminder } from '../../engine/types';
import { useSnapshot } from '../../clip/useClip';
import {
  MAX_REMINDERS,
  REPEAT_OPTIONS,
  TEXT_MAX,
  cleanText,
  formatWhen,
  repeatLabel,
  whenPresets,
} from '../../clip/reminders';
import { AppBar } from '../../ui/AppBar';
import { Button, ChoiceChips, Icon, ListItem, SectionTitle } from '../../ui/controls';
import { Snackbar, useSnackbar } from '../../ui/feedback';
import { radius, space, type, useTheme } from '../../theme';

export default function RemindersScreen() {
  const t = useTheme();
  const snap = useSnapshot();
  const snack = useSnackbar();
  const [items, setItems] = useState<Reminder[]>([]);
  const [text, setText] = useState('');
  const [when, setWhen] = useState(0);
  const [repeat, setRepeat] = useState<number>(0);
  const [sound, setSound] = useState(true);
  const [exact, setExact] = useState(true);
  const [saving, setSaving] = useState(false);

  // Re-read the list whenever the engine reports a change (a reminder fired, the clip synced).
  useEffect(() => {
    setItems(engine.getReminders());
    setExact(engine.canScheduleExact());
  }, [snap]);

  const presets = useMemo(() => whenPresets(Date.now()), [items]);
  const full = items.length >= MAX_REMINDERS;

  async function add() {
    const message = cleanText(text);
    if (!message) return snack.show('Type what the reminder should say.');
    if (full) return snack.show(`The clip keeps ${MAX_REMINDERS} reminders. Delete one first.`);
    setSaving(true);
    try {
      const allowed = await engine.requestNotifications();
      const r = engine.addReminder(presets[when].atMs, message, repeat, sound);
      if (!r) return snack.show('That time has passed. Pick a later one.');
      setText('');
      setItems(engine.getReminders());
      snack.show(allowed ? 'Reminder set.' : 'Set, but notifications are off. The clip will still beep.');
    } finally {
      setSaving(false);
    }
  }

  function remove(id: number) {
    engine.removeReminder(id);
    setItems(engine.getReminders());
  }

  return (
    <View style={[styles.fill, { backgroundColor: t.c.background }]}>
      <AppBar title="Reminders" />
      <ScrollView contentContainerStyle={styles.content}>
        {!exact ? (
          <View style={[styles.note, { backgroundColor: t.c.surfaceContainer }]}>
            <Icon name="alert-outline" size={20} color={t.c.madder} />
            <Text style={[type.bodyMedium, styles.noteText, { color: t.c.onSurface }]}>
              Android may deliver reminders a few minutes late until exact alarms are allowed.
            </Text>
            <Button label="Allow exact alarms" kind="tonal" onPress={() => engine.openExactAlarmSettings()} />
          </View>
        ) : null}

        <SectionTitle>Upcoming</SectionTitle>
        {items.length === 0 ? (
          <Text style={[type.bodyMedium, styles.empty, { color: t.c.onSurfaceVariant }]}>
            No reminders yet. Add one below.
          </Text>
        ) : (
          items.map((r) => (
            <ListItem
              key={r.id}
              icon={r.sound ? 'bell-ring-outline' : 'bell-outline'}
              title={r.text}
              detail={`${formatWhen(r.atMs, Date.now())} · ${repeatLabel(r.repeatMin)}`}
              trailing={<Icon name="delete-outline" size={22} color={t.c.madder} />}
              onPress={() => remove(r.id)}
            />
          ))
        )}

        <SectionTitle>New reminder</SectionTitle>
        <View style={[styles.card, { backgroundColor: t.c.surfaceContainer }]}>
          <Text style={[type.titleMedium, { color: t.c.onSurface }]}>What to say</Text>
          <TextInput
            value={text}
            onChangeText={(v) => setText(v.slice(0, TEXT_MAX * 2))}
            placeholder="Drink water"
            placeholderTextColor={t.c.onSurfaceVariant}
            maxLength={TEXT_MAX * 2}
            accessibilityLabel="What the reminder should say"
            style={[styles.input, { color: t.c.onSurface, borderColor: t.c.outline, backgroundColor: t.c.surface }]}
          />
          <Text style={[type.bodySmall, { color: t.c.onSurfaceVariant }]}>
            Up to {TEXT_MAX} letters and numbers. The clip shows it as it is.
          </Text>

          <ChoiceChips
            label="When"
            value={when}
            onChange={setWhen}
            options={presets.map((p, i) => ({ value: i, label: p.label }))}
          />
          <ChoiceChips label="Repeat" value={repeat} onChange={setRepeat} options={REPEAT_OPTIONS} />

          <View style={styles.row}>
            <View style={styles.rowText}>
              <Text style={[type.titleMedium, { color: t.c.onSurface }]}>Beep on the clip</Text>
              <Text style={[type.bodySmall, { color: t.c.onSurfaceVariant }]}>
                Off: the clip shows the message without a sound.
              </Text>
            </View>
            <Switch value={sound} onValueChange={setSound} accessibilityLabel="Beep on the clip" />
          </View>

          <Button
            label={full ? `Full (${MAX_REMINDERS})` : 'Set reminder'}
            icon="alarm-plus"
            onPress={add}
            disabled={full}
            busy={saving}
          />
        </View>
      </ScrollView>
      <Snackbar text={snack.msg} id={snack.id} bottom={16} />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: { flex: 1 },
  content: { padding: space.lg, gap: space.sm, paddingBottom: space.xxl },
  empty: { paddingVertical: space.md },
  note: { borderRadius: radius.lg, padding: space.md, gap: space.sm },
  noteText: { flexShrink: 1 },
  card: { borderRadius: radius.lg, padding: space.lg, gap: space.md },
  input: {
    borderWidth: 1,
    borderRadius: radius.md,
    paddingHorizontal: space.md,
    paddingVertical: space.sm,
    fontSize: 16,
  },
  row: { flexDirection: 'row', alignItems: 'center', gap: space.md },
  rowText: { flex: 1, gap: 2 },
});
