// Top app bar: the indigo band of the bag, with the bamboo border along its hem.
import { ReactNode } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import { useSafeAreaInsets } from 'react-native-safe-area-context';
import { type, useTheme } from '../theme';
import { BambooBorder } from './BambooBorder';

export function AppBar({ title, right }: { title: string; right?: ReactNode }) {
  const t = useTheme();
  const insets = useSafeAreaInsets();
  return (
    <View style={{ backgroundColor: t.c.bar }}>
      <View style={[styles.row, { paddingTop: insets.top + 8 }]}>
        <Text style={[type.titleLarge, styles.title, { color: t.c.onBar }]} accessibilityRole="header" numberOfLines={1}>
          {title}
        </Text>
        {right}
      </View>
      <BambooBorder />
    </View>
  );
}

const styles = StyleSheet.create({
  row: { flexDirection: 'row', alignItems: 'center', minHeight: 64, paddingHorizontal: 16, paddingBottom: 4, gap: 8 },
  title: { flex: 1, fontSize: 24, lineHeight: 32 },
});
