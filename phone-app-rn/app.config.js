// Expo app config. The Android project (android/) is generated from this by
// `npx expo prebuild`; don't edit android/ by hand.
//
// Same package name and signing key as the old Kotlin app, so this APK installs over it
// and keeps the saved clip, the pairing and "Notification access".
const runNumber = parseInt(process.env.GITHUB_RUN_NUMBER || '', 10);

module.exports = {
  expo: {
    name: 'My petPanda',
    slug: 'bag-clip',
    version: '2.0.0',
    orientation: 'portrait',
    icon: './assets/icon.png',
    scheme: 'bagclip',
    userInterfaceStyle: 'automatic',
    platforms: ['android', 'web'],
    android: {
      package: 'com.bagclip.app',
      // Each GitHub build gets a higher number, so a new APK installs over the old one.
      versionCode: Number.isFinite(runNumber) ? runNumber : 1,
      adaptiveIcon: {
        backgroundColor: '#F4F1EA',
        foregroundImage: './assets/android-icon-foreground.png',
        backgroundImage: './assets/android-icon-background.png',
        monochromeImage: './assets/android-icon-monochrome.png',
      },
      predictiveBackGestureEnabled: false,
      allowBackup: false,
      // Added by template libraries, not needed by this app.
      blockedPermissions: [
        'android.permission.SYSTEM_ALERT_WINDOW',
        'android.permission.READ_EXTERNAL_STORAGE',
        'android.permission.WRITE_EXTERNAL_STORAGE',
      ],
    },
    web: { favicon: './assets/favicon.png', output: 'single' },
    plugins: ['expo-router', './plugins/withBagClip'],
    experiments: { typedRoutes: true },
  },
};
