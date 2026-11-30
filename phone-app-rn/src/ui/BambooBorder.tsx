// The resist-printed border under the app bar: a repeat of bamboo leaves and dots, the
// way a dabu block leaves undyed cloth showing through the indigo.
import { memo } from 'react';
import Svg, { Circle, Defs, Path, Pattern, Rect } from 'react-native-svg';
import { useTheme } from '../theme';

export const BambooBorder = memo(function BambooBorder({ height = 14 }: { height?: number }) {
  const t = useTheme();
  return (
    <Svg width="100%" height={height} accessible={false} importantForAccessibility="no-hide-descendants">
      <Defs>
        <Pattern id="leaf" x="0" y="0" width="28" height={height} patternUnits="userSpaceOnUse">
          <Rect width="28" height={height} fill={t.c.bar} />
          {/* two leaves leaning off a node, then a dot */}
          <Path d={`M3 ${height - 3} Q8 ${height - 11} 14 ${height - 9} Q9 ${height - 5} 3 ${height - 3}z`} fill={t.c.barPrint} />
          <Path d={`M14 ${height - 9} Q19 ${height - 13} 24 ${height - 6} Q18 ${height - 6} 14 ${height - 9}z`} fill={t.c.barPrint} opacity={0.85} />
          <Circle cx="25" cy={height - 11} r="1.4" fill={t.c.barPrint} />
        </Pattern>
      </Defs>
      <Rect width="100%" height={height} fill="url(#leaf)" />
    </Svg>
  );
});
