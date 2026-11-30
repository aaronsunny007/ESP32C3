// Setup progress as a running stitch through the cloth: a knot for each step, the done
// ones tied off in ink, the current one ringed, the rest still to sew.
import { memo } from 'react';
import { View } from 'react-native';
import Svg, { Circle, Line } from 'react-native-svg';
import { useTheme } from '../theme';

export const StitchProgress = memo(function StitchProgress({
  steps,
  current,
  width,
}: {
  steps: number;
  current: number;
  width: number;
}) {
  const t = useTheme();
  const pad = 10;
  const gap = (width - pad * 2) / Math.max(1, steps - 1);
  const xs = Array.from({ length: steps }, (_, i) => pad + i * gap);
  return (
    <View
      accessible
      accessibilityRole="progressbar"
      accessibilityLabel={`Step ${current + 1} of ${steps}`}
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
    </View>
  );
});
