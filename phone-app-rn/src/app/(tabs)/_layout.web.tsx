// Web build only (design previews with the demo engine): the same three destinations as
// the Android app, drawn as a Material 3 navigation bar at the bottom like on the phone.
import { Pressable, StyleSheet, Text, View } from 'react-native';
import { Redirect } from 'expo-router';
import { Tabs, type BottomTabBarProps } from 'expo-router/js-tabs';
import { needsSetup, useSnapshot } from '../../clip/useClip';
import { Icon, type IconName } from '../../ui/controls';
import { type, useTheme } from '../../theme';

const TABS: Record<string, { label: string; icon: IconName; iconOn: IconName }> = {
  clip: { label: 'Clip', icon: 'music-note-outline', iconOn: 'music-note' },
  reminders: { label: 'Reminders', icon: 'alarm', iconOn: 'alarm' },
  settings: { label: 'Settings', icon: 'tune-variant', iconOn: 'tune-variant' },
  about: { label: 'About', icon: 'information-outline', iconOn: 'information' },
};

function NavBar({ state, navigateToTab, insets }: BottomTabBarProps) {
  const t = useTheme();
  return (
    <View style={[styles.bar, { backgroundColor: t.c.surface, paddingBottom: insets.bottom + 12 }]} accessibilityRole="tablist">
      {state.routes.map((r, i) => {
        const tab = TABS[r.name];
        if (!tab) return null;
        const on = i === state.index;
        return (
          <Pressable
            key={r.key}
            onPress={() => navigateToTab(r.key)}
            accessibilityRole="tab"
            accessibilityState={{ selected: on }}
            accessibilityLabel={tab.label}
            style={styles.item}
          >
            <View style={[styles.pill, on && { backgroundColor: t.c.primaryContainer }]}>
              <Icon name={on ? tab.iconOn : tab.icon} size={24} color={on ? t.c.onPrimaryContainer : t.c.onSurfaceVariant} />
            </View>
            <Text style={[type.labelMedium, { color: on ? t.c.onSurface : t.c.onSurfaceVariant }]}>{tab.label}</Text>
          </Pressable>
        );
      })}
    </View>
  );
}

export default function TabsLayout() {
  const snap = useSnapshot();
  if (needsSetup(snap)) return <Redirect href="/setup" />;
  return (
    <Tabs tabBar={(p) => <NavBar {...p} />} screenOptions={{ headerShown: false }}>
      <Tabs.Screen name="clip" />
      <Tabs.Screen name="reminders" />
      <Tabs.Screen name="settings" />
      <Tabs.Screen name="about" />
    </Tabs>
  );
}

const styles = StyleSheet.create({
  bar: { flexDirection: 'row', paddingTop: 12 },
  item: { flex: 1, alignItems: 'center', gap: 4, minHeight: 48 },
  pill: { width: 64, height: 32, borderRadius: 16, alignItems: 'center', justifyContent: 'center' },
});
