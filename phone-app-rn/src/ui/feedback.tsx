// Snackbar (transient feedback) and a Material confirm dialog (decisions that must interrupt).
import { useEffect, useState } from 'react';
import { Modal, Pressable, StyleSheet, Text, View } from 'react-native';
import Animated, { FadeInDown, FadeOutDown, ReduceMotion } from 'react-native-reanimated';
import { radius, type, useTheme } from '../theme';
import { Button } from './controls';

export function useSnackbar() {
  const [msg, setMsg] = useState<{ text: string; id: number } | null>(null);
  useEffect(() => {
    if (!msg) return;
    const id = setTimeout(() => setMsg(null), 4000);
    return () => clearTimeout(id);
  }, [msg]);
  return { msg: msg?.text ?? null, id: msg?.id ?? 0, show: (text: string) => setMsg({ text, id: Date.now() }) };
}

export function Snackbar({ text, id, bottom }: { text: string | null; id: number; bottom: number }) {
  const t = useTheme();
  if (!text) return null;
  return (
    <Animated.View
      key={id}
      entering={FadeInDown.duration(220).reduceMotion(ReduceMotion.System)}
      exiting={FadeOutDown.duration(160).reduceMotion(ReduceMotion.System)}
      style={[styles.snack, { bottom, backgroundColor: t.dark ? t.c.onSurface : t.c.onSurface }]}
      accessibilityLiveRegion="polite"
      accessibilityRole="alert"
    >
      <Text style={[type.bodyMedium, { color: t.dark ? t.c.background : t.c.surface }]}>{text}</Text>
    </Animated.View>
  );
}

export function ConfirmDialog({
  visible,
  title,
  body,
  confirm,
  onConfirm,
  onCancel,
  danger,
}: {
  visible: boolean;
  title: string;
  body: string;
  confirm: string;
  onConfirm: () => void;
  onCancel: () => void;
  danger?: boolean;
}) {
  const t = useTheme();
  return (
    <Modal visible={visible} transparent animationType="fade" onRequestClose={onCancel} statusBarTranslucent>
      <Pressable style={[styles.scrim, { backgroundColor: t.c.scrim }]} onPress={onCancel} accessibilityLabel="Close">
        <Pressable style={[styles.dialog, { backgroundColor: t.c.surface }]} onPress={() => {}} accessibilityViewIsModal>
          <Text style={[type.headlineSmall, { color: t.c.onSurface }]} accessibilityRole="header">
            {title}
          </Text>
          <Text style={[type.bodyMedium, { color: t.c.onSurfaceVariant }]}>{body}</Text>
          <View style={styles.actions}>
            <Button kind="text" label="Cancel" onPress={onCancel} />
            <Button kind={danger ? 'danger' : 'filled'} label={confirm} onPress={onConfirm} />
          </View>
        </Pressable>
      </Pressable>
    </Modal>
  );
}

const styles = StyleSheet.create({
  snack: {
    position: 'absolute',
    left: 16,
    right: 16,
    minHeight: 48,
    borderRadius: radius.sm,
    paddingHorizontal: 16,
    paddingVertical: 14,
    justifyContent: 'center',
    elevation: 6,
  },
  scrim: { flex: 1, alignItems: 'center', justifyContent: 'center', padding: 24 },
  dialog: { width: '100%', maxWidth: 400, borderRadius: radius.xl, padding: 24, gap: 16 },
  actions: { flexDirection: 'row', justifyContent: 'flex-end', gap: 8, marginTop: 8 },
});
