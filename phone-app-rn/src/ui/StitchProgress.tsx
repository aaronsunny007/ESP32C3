// Setup progress as a running stitch through the cloth: a knot for each step, the done
// ones tied off in ink, the current one ringed, the rest still to sew.
import { memo } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import Svg, { Circle, Line } from 'react-native-svg';
import { type, useTheme } from '../theme';

export const StitchProgress = memo(function StitchProgress({
  labels,
  current,
  width,
}: {
  /** Step names; the stations either side of the current one are named under the stitch. */
  labels: readonly string[];
  current: number;
  width: number;
}) {
  const t = useTheme();
  const steps = labels.length;
  const pad = 10;
  const gap = (width - pad * 2) / Math.max(1, steps - 1);
  const xs = Array.from({ length: steps }, (_, i) => pad + i * gap);
  return (
    <View
      accessible
      accessibilityRole="progressbar"
      accessibilityLabel={`Step ${current + 1} of ${steps}: ${labels[current]}`}
      accessibilityValue={{ min: 1, max: steps, now: current + 1 }}
    >
      <Svg width={width} height={24}>
        {xs.slice(0, -1).map((x, i) => (
          <Line
            key={i}
            x1={x + 7}
            y1={12}
            x2={x + gap - 7}
            y2={12}
            stroke={i < current ? t.c.primary : t.c.outlineVariant}
            strokeWidth={2.5}
            strokeDasharray="6 5"
            strokeLinecap="round"
          />
        ))}
        {xs.map((x, i) =>
          i < current ? (
            <Circle key={i} cx={x} cy={12} r={5} fill={t.c.primary} />
          ) : i === current ? (
            <Circle key={i} cx={x} cy={12} r={7} fill="none" stroke={t.c.primary} strokeWidth={2.5} />
          ) : (
            <Circle key={i} cx={x} cy={12} r={4} fill="none" stroke={t.c.outline} strokeWidth={1.5} />
          ),
        )}
      </Svg>
      <View style={[styles.labels, { width }]}>
        <Text style={[type.labelMedium, styles.side, { color: t.c.onSurfaceVariant }]} numberOfLines={1}>
          {current > 0 ? `‹ ${labels[current - 1]}` : ''}
        </Text>
        <Text style={[type.labelLarge, styles.mid, { color: t.c.primary }]} numberOfLines={1}>
          {labels[current]}
        </Text>
        <Text style={[type.labelMedium, styles.side, styles.right, { color: t.c.onSurfaceVariant }]} numberOfLines={1}>
          {current < steps - 1 ? `${labels[current + 1]} ›` : ''}
        </Text>
      </View>
    </View>
  );
});

const styles = StyleSheet.create({
  labels: { flexDirection: 'row', alignItems: 'center', marginTop: 4 },
  side: { flex: 1 },
  mid: { flex: 1.2, textAlign: 'center' },
  right: { textAlign: 'right' },
});
