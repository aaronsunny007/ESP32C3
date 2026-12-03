// The panda from the clip's firmware, printed on the cloth like a carved wooden block:
// the panda's dark parts are inked squares, and a second block in another ink sits a hair off
// register. When `pressKey` changes (a new state worth marking) the block presses down.
import { memo, useEffect, useMemo } from 'react';
import { View } from 'react-native';
import Animated, {
  Easing,
  ReduceMotion,
  useAnimatedStyle,
  useReducedMotion,
  useSharedValue,
  withTiming,
} from 'react-native-reanimated';
import Svg, { Path } from 'react-native-svg';
import { MOOD_HAPPY, MOOD_SLEEP } from '../oled/assets';
import { decodeBase64 } from '../oled/base64';
import { pandaFrame } from '../oled/screens';
import { useTheme } from '../theme';
import { bitmapToBuffer, oledToInk, stampPath } from './pixels';

export type PandaPose = 'wave' | 'look' | 'eat' | 'doze' | 'happy' | 'sleep' | 'rest';

// Frames of the idle animation (panda_anim.h): 0 rest, 1-2 look around, 4-5 wave,
// 6-7 bamboo, 8-10 dozing.
const POSE_FRAME: Partial<Record<PandaPose, number>> = { rest: 0, look: 1, wave: 4, eat: 6, doze: 9 };

function poseBits(pose: PandaPose): Uint8Array {
  if (pose === 'happy') return decodeBase64(MOOD_HAPPY);
  if (pose === 'sleep') return decodeBase64(MOOD_SLEEP);
  return pandaFrame(POSE_FRAME[pose] ?? 0);
}

type Props = {
  pose: PandaPose;
  size: number;
  /** Change it to press the block again (e.g. the setup step). */
  pressKey?: string | number;
  accessibilityLabel?: string;
};

export const PandaStamp = memo(function PandaStamp({ pose, size, pressKey, accessibilityLabel }: Props) {
  const t = useTheme();
  const reduce = useReducedMotion();
  // Dark ink on light cloth inks the panda's dark parts; light ink on indigo cloth (dark
  // theme) prints the fur itself, the way the OLED draws it.
  const d = useMemo(() => {
    const px = bitmapToBuffer(poseBits(pose), 64, 64);
    return stampPath(t.dark ? px : oledToInk(px, 64, 64), 64, 64);
  }, [pose, t.dark]);

  const press = useSharedValue(1);
  useEffect(() => {
    if (reduce) return;
    press.value = 0;
    press.value = withTiming(1, { duration: 520, easing: Easing.out(Easing.exp), reduceMotion: ReduceMotion.System });
  }, [pressKey, pose, reduce, press]);

  const ink = useAnimatedStyle(() => ({
    opacity: 0.35 + 0.65 * press.value,
    transform: [{ scale: 1.06 - 0.06 * press.value }],
  }));
  // The second block lands 2 px off and settles to a 0.7 px mis-registration.
  const offset = useAnimatedStyle(() => ({
    opacity: 0.55 * press.value,
    transform: [{ translateX: 2 - 1.3 * press.value }, { translateY: 1.4 - 0.9 * press.value }],
  }));

  return (
    <View
      style={{ width: size, height: size }}
      accessible={!!accessibilityLabel}
      accessibilityRole={accessibilityLabel ? 'image' : undefined}
      accessibilityLabel={accessibilityLabel}
    >
      <Animated.View style={[{ position: 'absolute', width: size, height: size }, offset]}>
        <Svg width={size} height={size} viewBox="0 0 64 64">
          <Path d={d} fill={t.c.stampOffset} />
        </Svg>
      </Animated.View>
      <Animated.View style={[{ position: 'absolute', width: size, height: size }, ink]}>
        <Svg width={size} height={size} viewBox="0 0 64 64">
          <Path d={d} fill={t.c.stampInk} />
        </Svg>
      </Animated.View>
    </View>
  );
});
