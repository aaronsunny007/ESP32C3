import { Stack } from 'expo-router';
import { useFonts } from 'expo-font';
import { StatusBar } from 'expo-status-bar';
import MaterialCommunityIcons from '@expo/vector-icons/MaterialCommunityIcons';
import { SafeAreaProvider } from 'react-native-safe-area-context';
import { useTheme } from '../theme';

export default function RootLayout() {
  const t = useTheme();
  const [loaded] = useFonts({
    'Baloo2-Medium': require('../../assets/fonts/Baloo2-Medium.ttf'),
    'Baloo2-Bold': require('../../assets/fonts/Baloo2-Bold.ttf'),
    'Baloo2-ExtraBold': require('../../assets/fonts/Baloo2-ExtraBold.ttf'),
    ...MaterialCommunityIcons.font,
  });
  if (!loaded) return null;
  return (
    <SafeAreaProvider>
      {/* The app bar is indigo cloth in both themes, so the status bar text is light. */}
      <StatusBar style="light" />
      <Stack screenOptions={{ headerShown: false, contentStyle: { backgroundColor: t.c.background } }} />
    </SafeAreaProvider>
  );
}
