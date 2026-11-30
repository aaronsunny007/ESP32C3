// Material 3 controls themed in the block-print inks. States read as printed marks: a
// selected segment is a filled stamp, an unselected one an outline, a disabled one struck through.
import { memo, ReactNode } from 'react';
import { ActivityIndicator, Pressable, StyleSheet, Text, View, type ViewStyle } from 'react-native';
import MaterialCommunityIcons from '@expo/vector-icons/MaterialCommunityIcons';
import { radius, type, useTheme, type Theme } from '../theme';
import type { Tone } from '../clip/useClip';

export type IconName = keyof typeof MaterialCommunityIcons.glyphMap;

export function Icon({ name, size = 24, color }: { name: IconName; size?: number; color: string }) {
  return <MaterialCommunityIcons name={name} size={size} color={color} />;
}

/** A disabled control is struck through, like a cancelled mark on the cloth. */
function Strike({ color }: { color: string }) {
  return <View pointerEvents="none" style={[styles.strike, { backgroundColor: color }]} />;
}

type ButtonKind = 'filled' | 'tonal' | 'outlined' | 'text' | 'danger';

export function Button({
  label,
  onPress,
  kind = 'filled',
  icon,
  disabled,
  busy,
  style,
  accessibilityHint,
}: {
  label: string;
  onPress: () => void;
  kind?: ButtonKind;
  icon?: IconName;
  disabled?: boolean;
  busy?: boolean;
  style?: ViewStyle;
  accessibilityHint?: string;
}) {
  const t = useTheme();
  const { bg, fg, border } = buttonColors(t, kind);
  return (
    <Pressable
      onPress={onPress}
      disabled={disabled || busy}
      accessibilityRole="button"
      accessibilityLabel={label}
      accessibilityHint={accessibilityHint}
      accessibilityState={{ disabled: !!disabled, busy: !!busy }}
      android_ripple={{ color: t.dark ? 'rgba(255,255,255,0.16)' : 'rgba(30,27,34,0.12)', borderless: false }}
      style={({ pressed }) => [
        styles.button,
        disabled
          ? { backgroundColor: 'transparent', borderColor: t.c.outlineVariant }
          : { backgroundColor: bg, borderColor: border },
        kind === 'text' && styles.textButton,
        pressed && styles.pressed,
        style,
      ]}
    >
      {busy ? <ActivityIndicator size="small" color={fg} /> : icon ? <Icon name={icon} size={18} color={disabled ? t.c.onSurfaceVariant : fg} /> : null}
      <Text style={[type.labelLarge, { color: disabled ? t.c.onSurfaceVariant : fg }]}>{label}</Text>
      {disabled && !busy ? <Strike color={t.c.onSurfaceVariant} /> : null}
    </Pressable>
  );
}

function buttonColors(t: Theme, kind: ButtonKind) {
  const c = t.c;
  switch (kind) {
    case 'filled':
      return { bg: c.primary, fg: c.onPrimary, border: c.primary };
    case 'tonal':
      return { bg: c.primaryContainer, fg: c.onPrimaryContainer, border: c.primaryContainer };
    case 'outlined':
      return { bg: 'transparent', fg: c.primary, border: c.outline };
    case 'danger':
      return { bg: 'transparent', fg: c.madder, border: c.outline };
    default:
      return { bg: 'transparent', fg: c.primary, border: 'transparent' };
  }
}

/** Extended FAB: the screen's one primary action. */
export function Fab({
  label,
  icon,
  onPress,
  tone = 'primary',
  disabled,
  struck,
  accessibilityHint,
}: {
  label: string;
  icon: IconName;
  onPress: () => void;
  tone?: 'primary' | 'madder';
  disabled?: boolean;
  /** Looks unavailable but still answers a tap (with an explanation). */
  struck?: boolean;
  accessibilityHint?: string;
}) {
  const t = useTheme();
  const off = disabled || struck;
  const bg = off ? t.c.surfaceContainer : tone === 'madder' ? t.c.madderContainer : t.c.primaryContainer;
  const fg = off ? t.c.onSurfaceVariant : tone === 'madder' ? t.c.onMadderContainer : t.c.onPrimaryContainer;
  return (
    <Pressable
      onPress={onPress}
      disabled={disabled}
      accessibilityRole="button"
      accessibilityLabel={label}
      accessibilityHint={accessibilityHint}
      accessibilityState={{ disabled: !!disabled }}
      android_ripple={{ color: 'rgba(0,0,0,0.12)' }}
      style={({ pressed }) => [
        styles.fab,
        { backgroundColor: bg, shadowColor: t.c.onSurface },
        off && styles.fabOff,
        pressed && styles.pressed,
      ]}
    >
      <Icon name={icon} size={24} color={fg} />
      <Text style={[type.labelLarge, { color: fg }]}>{label}</Text>
      {off ? <Strike color={fg} /> : null}
    </Pressable>
  );
}

export function toneColors(t: Theme, tone: Tone) {
  const c = t.c;
  switch (tone) {
    case 'connected':
      return { bg: c.connectedContainer, fg: c.onConnectedContainer, dot: c.connected };
    case 'attention':
      return { bg: c.turmericContainer, fg: c.onTurmericContainer, dot: c.turmeric };
    case 'problem':
      return { bg: c.madderContainer, fg: c.onMadderContainer, dot: c.madder };
    case 'busy':
      return { bg: c.primaryContainer, fg: c.onPrimaryContainer, dot: c.primary };
    default:
      return { bg: c.surfaceContainer, fg: c.onSurfaceVariant, dot: c.outline };
  }
}

/** Status chip: a printed dot (filled when connected, ring otherwise) and the label. */
export const StatusChip = memo(function StatusChip({ label, tone }: { label: string; tone: Tone }) {
  const t = useTheme();
  const { bg, fg, dot } = toneColors(t, tone);
  const filled = tone === 'connected';
  return (
    <View style={[styles.chip, { backgroundColor: bg }]} accessible accessibilityLabel={`Clip: ${label}`}>
      <View style={[styles.dot, filled ? { backgroundColor: dot } : { borderColor: dot, borderWidth: 2 }]} />
      <Text style={[type.labelLarge, { color: fg }]}>{label}</Text>
    </View>
  );
});

/** Segmented buttons (Material 3). */
export function Segmented<T extends string | number>({
  options,
  value,
  onChange,
  disabled,
  label,
}: {
  options: ReadonlyArray<{ value: T; label: string }>;
  value: T;
  onChange: (v: T) => void;
  disabled?: boolean;
  label: string;
}) {
  const t = useTheme();
  return (
    <View
      style={[styles.segmented, { borderColor: disabled ? t.c.outlineVariant : t.c.outline }]}
      accessibilityRole="radiogroup"
      accessibilityLabel={label}
    >
      {options.map((o, i) => {
        const on = o.value === value;
        return (
          <Pressable
            key={String(o.value)}
            onPress={() => onChange(o.value)}
            disabled={disabled}
            accessibilityRole="radio"
            accessibilityState={{ checked: on, disabled: !!disabled }}
            accessibilityLabel={o.label}
            android_ripple={{ color: 'rgba(0,0,0,0.1)' }}
            style={[
              styles.segment,
              i > 0 && { borderLeftWidth: 1, borderLeftColor: t.c.outline },
              on && { backgroundColor: t.c.primaryContainer },
            ]}
          >
            {on ? <Icon name="check" size={16} color={t.c.onPrimaryContainer} /> : null}
            <Text style={[type.labelLarge, { color: on ? t.c.onPrimaryContainer : disabled ? t.c.onSurfaceVariant : t.c.onSurface }]} numberOfLines={1}>
              {o.label}
            </Text>
            {disabled ? <Strike color={t.c.onSurfaceVariant} /> : null}
          </Pressable>
        );
      })}
    </View>
  );
}

/** Filter-chip row for picking one of a few presets. */
export function ChoiceChips<T extends number>({
  options,
  value,
  onChange,
  disabled,
  label,
}: {
  options: ReadonlyArray<{ value: T; label: string }>;
  value: T;
  onChange: (v: T) => void;
  disabled?: boolean;
  label: string;
}) {
  const t = useTheme();
  return (
    <View style={styles.chips} accessibilityRole="radiogroup" accessibilityLabel={label}>
      {options.map((o) => {
        const on = o.value === value;
        return (
          <Pressable
            key={o.value}
            onPress={() => onChange(o.value)}
            disabled={disabled}
            accessibilityRole="radio"
            accessibilityState={{ checked: on, disabled: !!disabled }}
            accessibilityLabel={o.label}
            hitSlop={{ top: 8, bottom: 8 }}
            style={[
              styles.filterChip,
              on
                ? { backgroundColor: t.c.primaryContainer, borderColor: t.c.primaryContainer }
                : { borderColor: t.c.outline },
            ]}
          >
            {on ? <Icon name="check" size={16} color={t.c.onPrimaryContainer} /> : null}
            <Text style={[type.labelLarge, { color: on ? t.c.onPrimaryContainer : t.c.onSurfaceVariant }]}>{o.label}</Text>
            {disabled ? <Strike color={t.c.onSurfaceVariant} /> : null}
          </Pressable>
        );
      })}
    </View>
  );
}

/** A list row: leading icon, text, optional trailing element; pressable when onPress is set. */
export function ListItem({
  icon,
  title,
  detail,
  trailing,
  onPress,
  danger,
}: {
  icon?: IconName;
  title: string;
  detail?: string;
  trailing?: ReactNode;
  onPress?: () => void;
  danger?: boolean;
}) {
  const t = useTheme();
  const fg = danger ? t.c.madder : t.c.onSurface;
  const body = (
    <>
      {icon ? <Icon name={icon} size={24} color={danger ? t.c.madder : t.c.onSurfaceVariant} /> : null}
      <View style={styles.listText}>
        <Text style={[type.bodyLarge, { color: fg }]}>{title}</Text>
        {detail ? <Text style={[type.bodyMedium, { color: t.c.onSurfaceVariant }]}>{detail}</Text> : null}
      </View>
      {trailing}
    </>
  );
  if (!onPress) return <View style={styles.listItem}>{body}</View>;
  return (
    <Pressable
      onPress={onPress}
      accessibilityRole="button"
      accessibilityLabel={detail ? `${title}. ${detail}` : title}
      android_ripple={{ color: 'rgba(0,0,0,0.08)' }}
      style={({ pressed }) => [styles.listItem, pressed && { backgroundColor: t.c.surfaceContainer }]}
    >
      {body}
    </Pressable>
  );
}

export function SectionTitle({ children }: { children: string }) {
  const t = useTheme();
  return (
    <Text style={[type.titleSmall, styles.section, { color: t.c.primary }]} accessibilityRole="header">
      {children}
    </Text>
  );
}

const styles = StyleSheet.create({
  button: {
    minHeight: 48,
    paddingHorizontal: 24,
    borderRadius: radius.full,
    borderWidth: 1,
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'center',
    gap: 8,
    overflow: 'hidden',
  },
  textButton: { paddingHorizontal: 12 },
  strike: { position: 'absolute', left: 10, right: 10, top: '50%', height: 1.5, marginTop: -0.75 },
  fabOff: { elevation: 0, shadowOpacity: 0 },
  pressed: { opacity: 0.88 },
  fab: {
    minHeight: 56,
    paddingHorizontal: 20,
    borderRadius: radius.lg,
    flexDirection: 'row',
    alignItems: 'center',
    gap: 12,
    elevation: 3,
    shadowOffset: { width: 0, height: 2 },
    shadowOpacity: 0.18,
    shadowRadius: 6,
    overflow: 'hidden',
  },
  chip: {
    flexDirection: 'row',
    alignItems: 'center',
    alignSelf: 'flex-start',
    gap: 8,
    minHeight: 32,
    paddingHorizontal: 12,
    borderRadius: radius.sm,
  },
  dot: { width: 10, height: 10, borderRadius: 5 },
  segmented: { flexDirection: 'row', borderWidth: 1, borderRadius: radius.full, overflow: 'hidden', minHeight: 48 },
  segment: { flex: 1, flexDirection: 'row', alignItems: 'center', justifyContent: 'center', gap: 6, paddingHorizontal: 6 },
  chips: { flexDirection: 'row', flexWrap: 'wrap', gap: 8 },
  filterChip: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 6,
    minHeight: 32,
    paddingHorizontal: 14,
    borderRadius: radius.sm,
    borderWidth: 1,
  },
  listItem: { flexDirection: 'row', alignItems: 'center', gap: 16, minHeight: 56, paddingVertical: 8, paddingHorizontal: 16 },
  listText: { flex: 1, gap: 2 },
  section: { paddingHorizontal: 16, paddingTop: 24, paddingBottom: 8 },
});
