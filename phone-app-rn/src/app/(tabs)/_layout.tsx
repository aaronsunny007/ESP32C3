import { Redirect } from 'expo-router';
import { NativeTabs } from 'expo-router/native-tabs';
import { needsSetup, useSnapshot } from '../../clip/useClip';
import { useTheme } from '../../theme';

/** Material navigation bar: Clip · Reminders · Settings · About. */
export default function TabsLayout() {
  const t = useTheme();
  const snap = useSnapshot();
  if (needsSetup(snap)) return <Redirect href="/setup" />;
  return (
    <NativeTabs
      backgroundColor={t.c.surface}
      indicatorColor={t.c.primaryContainer}
      rippleColor={t.c.primaryContainer}
      iconColor={{ default: t.c.onSurfaceVariant, selected: t.c.onPrimaryContainer }}
      labelStyle={{ default: { color: t.c.onSurfaceVariant }, selected: { color: t.c.onSurface } }}
      labelVisibilityMode="labeled"
    >
      <NativeTabs.Trigger name="clip">
        <NativeTabs.Trigger.Label>Clip</NativeTabs.Trigger.Label>
        <NativeTabs.Trigger.Icon md="music_note" />
      </NativeTabs.Trigger>
      <NativeTabs.Trigger name="reminders">
        <NativeTabs.Trigger.Label>Reminders</NativeTabs.Trigger.Label>
        <NativeTabs.Trigger.Icon md="alarm" />
      </NativeTabs.Trigger>
      <NativeTabs.Trigger name="settings">
        <NativeTabs.Trigger.Label>Settings</NativeTabs.Trigger.Label>
        <NativeTabs.Trigger.Icon md="tune" />
      </NativeTabs.Trigger>
      <NativeTabs.Trigger name="about">
        <NativeTabs.Trigger.Label>About</NativeTabs.Trigger.Label>
        <NativeTabs.Trigger.Icon md="info" />
      </NativeTabs.Trigger>
    </NativeTabs>
  );
}
