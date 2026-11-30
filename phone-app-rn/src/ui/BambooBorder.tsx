// The resist-printed border under the app bar: a bamboo cane with its nodes running along
// the hem, leaves rising off each node and a dot between, the way a dabu block leaves
// undyed cloth showing through the indigo.
import { memo } from 'react';
import Svg, { Circle, Defs, Path, Pattern, Rect } from 'react-native-svg';
import { useTheme } from '../theme';

const TILE = 34;

export const BambooBorder = memo(function BambooBorder({ height = 22 }: { height?: number }) {
  const t = useTheme();
  const cane = height - 5; // the cane's centre line
  return (
    <Svg width="100%" height={height} accessible={false} importantForAccessibility="no-hide-descendants">
      <Defs>
        <Pattern id="bamboo" x="0" y="0" width={TILE} height={height} patternUnits="userSpaceOnUse">
          <Rect width={TILE} height={height} fill={t.c.bar} />
          {/* one cane segment with a node gap at its end */}
          <Rect x={1} y={cane - 1.6} width={TILE - 4} height={3.2} rx={1.6} fill={t.c.barPrint} />
          {/* a pair of leaves off the node, leaning right */}
          <Path d={`M${TILE - 3} ${cane - 2} Q${TILE - 12} ${cane - 14} ${TILE - 22} ${cane - 13} Q${TILE - 14} ${cane - 7} ${TILE - 3} ${cane - 2}z`} fill={t.c.barPrint} />
          <Path d={`M${TILE - 3} ${cane - 2} Q${TILE - 6} ${cane - 15} ${TILE - 12} ${cane - 17} Q${TILE - 9} ${cane - 8} ${TILE - 3} ${cane - 2}z`} fill={t.c.barPrint} opacity={0.8} />
          <Circle cx={7} cy={cane - 9} r={1.6} fill={t.c.barPrint} />
        </Pattern>
      </Defs>
      <Rect width="100%" height={height} fill="url(#bamboo)" />
    </Svg>
  );
});
