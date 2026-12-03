// Design tokens for "My petPanda": a hand block-printed cotton bag. Light is undyed kora
// cotton with iron-black and indigo inks; dark is indigo dabu-dyed cloth. Colours are
// Material 3 roles, so components ask for a job ("primary", "connected"), never a hex.
import { useColorScheme } from 'react-native';

export type Theme = {
  dark: boolean;
  c: {
    background: string;
    surface: string;
    surfaceContainer: string;
    surfaceHigh: string;
    onSurface: string;
    onSurfaceVariant: string;
    outline: string;
    outlineVariant: string;
    primary: string;
    onPrimary: string;
    primaryContainer: string;
    onPrimaryContainer: string;
    /** The app bar band: indigo cloth. */
    bar: string;
    onBar: string;
    /** Resist-printed bamboo leaves on the bar's lower border. */
    barPrint: string;
    connected: string;
    connectedContainer: string;
    onConnectedContainer: string;
    madder: string;
    madderContainer: string;
    onMadderContainer: string;
    turmeric: string;
    turmericContainer: string;
    onTurmericContainer: string;
    /** Ink of the printed panda stamps, and the offset second block. */
    stampInk: string;
    stampOffset: string;
    scrim: string;
    /** The clip itself: white front plate, black back, the OLED. */
    caseFront: string;
    caseFrontEdge: string;
    caseBack: string;
    /** Edge of the black back and ears, so the panda's outline reads on dark cloth. */
    caseRim: string;
    oledGlass: string;
    oledPixel: string;
  };
};

const light: Theme = {
  dark: false,
  c: {
    background: '#E8E3D8',
    surface: '#F3F0E8',
    surfaceContainer: '#DDD7CA',
    surfaceHigh: '#D1CABB',
    onSurface: '#1E1B22',
    onSurfaceVariant: '#4A4650',
    outline: '#77737D',
    outlineVariant: '#C4BEB1',
    primary: '#233C7A',
    onPrimary: '#F4F2EC',
    primaryContainer: '#D9DFF2',
    onPrimaryContainer: '#14244D',
    bar: '#233C7A',
    onBar: '#F4F2EC',
    barPrint: '#E3E6EE',
    connected: '#2F6B3F',
    connectedContainer: '#D3E8D5',
    onConnectedContainer: '#123A1E',
    madder: '#A8322A',
    madderContainer: '#F6D9D4',
    onMadderContainer: '#4E100B',
    turmeric: '#8A5A00',
    turmericContainer: '#F7E3B5',
    onTurmericContainer: '#3A2600',
    stampInk: '#1E1B22',
    stampOffset: '#A8322A',
    scrim: 'rgba(17, 14, 22, 0.62)',
    caseFront: '#FBFBF8',
    caseFrontEdge: '#D6D4CC',
    caseBack: '#17151B',
    caseRim: '#17151B',
    oledGlass: '#07080B',
    oledPixel: '#EAF1FF',
  },
};

const dark: Theme = {
  dark: true,
  c: {
    background: '#16234D',
    surface: '#1C2B5C',
    surfaceContainer: '#233468',
    surfaceHigh: '#2C3F7A',
    onSurface: '#EEEAE0',
    onSurfaceVariant: '#C5C8DC',
    outline: '#8E95B8',
    outlineVariant: '#3E5090',
    primary: '#BCCBF7',
    onPrimary: '#14244D',
    primaryContainer: '#3654A6',
    onPrimaryContainer: '#E3E9FC',
    bar: '#233C7A',
    onBar: '#F4F2EC',
    barPrint: '#D8DCE8',
    connected: '#8FD19E',
    connectedContainer: '#1F4A2C',
    onConnectedContainer: '#CFEFD5',
    madder: '#FFB4A8',
    madderContainer: '#7A221B',
    onMadderContainer: '#FFDAD4',
    turmeric: '#F2C35B',
    turmericContainer: '#5A3D00',
    onTurmericContainer: '#FFE5B0',
    stampInk: '#ECE9E1',
    stampOffset: '#6F8BDB',
    scrim: 'rgba(5, 9, 24, 0.7)',
    caseFront: '#F3F2EE',
    caseFrontEdge: '#BDBBB4',
    caseBack: '#05070D',
    caseRim: '#8E95B8',
    oledGlass: '#030406',
    oledPixel: '#EAF1FF',
  },
};

export function useTheme(): Theme {
  return useColorScheme() === 'dark' ? dark : light;
}

/** Material 3 type roles. Baloo 2 (Ek Type) carries headings; Roboto (system) the rest. */
export const type = {
  displaySmall: { fontFamily: 'Baloo2-ExtraBold', fontSize: 34, lineHeight: 42 },
  headlineMedium: { fontFamily: 'Baloo2-Bold', fontSize: 28, lineHeight: 36 },
  headlineSmall: { fontFamily: 'Baloo2-Bold', fontSize: 24, lineHeight: 32 },
  titleLarge: { fontFamily: 'Baloo2-Bold', fontSize: 22, lineHeight: 28 },
  titleMedium: { fontSize: 16, lineHeight: 24, fontWeight: '500' as const, letterSpacing: 0.15 },
  titleSmall: { fontSize: 14, lineHeight: 20, fontWeight: '500' as const, letterSpacing: 0.1 },
  bodyLarge: { fontSize: 16, lineHeight: 24, letterSpacing: 0.15 },
  bodyMedium: { fontSize: 14, lineHeight: 20, letterSpacing: 0.25 },
  bodySmall: { fontSize: 12, lineHeight: 16, letterSpacing: 0.4 },
  labelLarge: { fontSize: 14, lineHeight: 20, fontWeight: '500' as const, letterSpacing: 0.1 },
  labelMedium: { fontSize: 12, lineHeight: 16, fontWeight: '500' as const, letterSpacing: 0.5 },
};

export const space = { xs: 4, sm: 8, md: 12, lg: 16, xl: 24, xxl: 32 };
export const radius = { sm: 8, md: 12, lg: 16, xl: 28, full: 999 };
