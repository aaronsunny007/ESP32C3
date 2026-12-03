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
          <Rect x={1} y={cane - 1.2} width={TILE - 5} height={2.4} rx={1.2} fill={t.c.barPrint} />
          <Rect x={TILE - 4} y={cane - 2.2} width={2} height={4.4} rx={1} fill={t.c.barPrint} />
          {/* two long, pointed leaves hanging off the node, as dabu blocks cut them */}
          <Path d={`M${TILE - 4} ${cane - 2} C${TILE - 10} ${cane - 8} ${TILE - 18} ${cane - 11} ${TILE - 27} ${cane - 10} C${TILE - 18} ${cane - 6} ${TILE - 10} ${cane - 4} ${TILE - 4} ${cane - 2}z`} fill={t.c.barPrint} />
          <Path d={`M${TILE - 4} ${cane - 2} C${TILE - 7} ${cane - 9} ${TILE - 12} ${cane - 14} ${TILE - 19} ${cane - 16} C${TILE - 13} ${cane - 10} ${TILE - 9} ${cane - 6} ${TILE - 4} ${cane - 2}z`} fill={t.c.barPrint} opacity={0.75} />
          <Circle cx={7} cy={cane - 9} r={1.6} fill={t.c.barPrint} />
        </Pattern>
      </Defs>
      <Rect width="100%" height={height} fill="url(#bamboo)" />
    </Svg>
  );
});
