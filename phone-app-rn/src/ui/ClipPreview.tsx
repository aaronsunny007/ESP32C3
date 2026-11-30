// The clip, drawn as it is: the panda case (white front, black back with ears, the eye
// patches and nose) around a live copy of its 128x64 OLED. The screen content comes from
// src/oled, a pixel-exact port of the firmware's ui.cpp.
import { memo, useEffect, useMemo, useRef, useState } from 'react';
import { AppState, View } from 'react-native';
import { useIsFocused } from 'expo-router';
import Svg, { Circle, G, Path, Rect } from 'react-native-svg';
import { Gfx, H, W } from '../oled/gfx';
import { renderClip, type PreviewState } from '../oled/screens';
import { useTheme } from '../theme';
import { bufferPath } from './pixels';

const VIEW_W = 300;
const VIEW_H = 214;
const SCREEN_X = 38;
const SCREEN_Y = 46;
const SCALE = 1.75; // 128x64 → 224x112

function useFrame(state: PreviewState | null, live: boolean): string {
  const gfx = useRef(new Gfx()).current;
  const stateRef = useRef(state);
  stateRef.current = state;
  const [d, setD] = useState('');
  const [active, setActive] = useState(AppState.currentState === 'active');

  useEffect(() => {
    const sub = AppState.addEventListener('change', (s) => setActive(s === 'active'));
    return () => sub.remove();
  }, []);

  useEffect(() => {
    let last = '';
    const draw = () => {
      const s = stateRef.current;
      if (!s) {
        if (last !== '') setD((last = ''));
        return;
      }
      renderClip(gfx, s, Date.now());
      const next = bufferPath(gfx.px, W, H, 0.12);
      if (next !== last) setD((last = next));
    };
    draw();
    if (!live || !active) return;
    const id = setInterval(draw, 66); // ~15 fps: smooth enough for the scrolling title
    return () => clearInterval(id);
  }, [gfx, live, active, state === null]);

  return d;
}

type Props = {
  /** null = the clip's screen is off (asleep, out of range). */
  state: PreviewState | null;
  width: number;
  accessibilityLabel: string;
};

export const ClipPreview = memo(function ClipPreview({ state, width, accessibilityLabel }: Props) {
  const t = useTheme();
  const focused = useIsFocused();
  const d = useFrame(state, focused);
  const height = (width * VIEW_H) / VIEW_W;
  const c = t.c;

  const face = useMemo(
    () => (
      <>
        {/* ears and the black back peeking round the front */}
        <Circle cx={46} cy={34} r={30} fill={c.caseBack} />
        <Circle cx={254} cy={34} r={30} fill={c.caseBack} />
        <Rect x={6} y={14} width={288} height={198} rx={44} fill={c.caseBack} />
        <Rect x={14} y={20} width={272} height={184} rx={38} fill={c.caseFront} stroke={c.caseFrontEdge} strokeWidth={1} />
        {/* droopy eye patches either side of the screen, and the nose under it */}
        <Path d="M22 74 C24 54 40 46 46 64 C50 80 40 112 30 116 C22 118 20 92 22 74 Z" fill={c.caseBack} />
        <Path d="M278 74 C276 54 260 46 254 64 C250 80 260 112 270 116 C278 118 280 92 278 74 Z" fill={c.caseBack} />
        <Path d="M140 174 Q150 168 160 174 Q160 184 150 188 Q140 184 140 174 Z" fill={c.caseBack} />
        <Rect x={SCREEN_X - 6} y={SCREEN_Y - 6} width={224 + 12} height={112 + 12} rx={10} fill={c.caseBack} />
        <Rect x={SCREEN_X} y={SCREEN_Y} width={224} height={112} rx={3} fill={c.oledGlass} />
      </>
    ),
    [c],
  );

  return (
    <View
      style={{ width, height }}
      accessible
      accessibilityRole="image"
      accessibilityLabel={accessibilityLabel}
    >
      <Svg width={width} height={height} viewBox={`0 0 ${VIEW_W} ${VIEW_H}`}>
        {face}
        <G transform={`translate(${SCREEN_X} ${SCREEN_Y}) scale(${SCALE})`}>
          <Path d={d} fill={c.oledPixel} />
        </G>
      </Svg>
    </View>
  );
});
