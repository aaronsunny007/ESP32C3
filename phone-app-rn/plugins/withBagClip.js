// Signs every build (debug and release) with the repo's fixed key, bagclip-debug.keystore,
// the same key the old Kotlin app used. Android only installs an update over the old app
// if the key matches; with a fresh key per build you'd have to uninstall first and redo
// notification access, "Allow restricted settings" and the battery setting every time.
// This is a debug key for a personal, sideloaded app, not for the Play Store.
const fs = require('fs');
const path = require('path');
const { withDangerousMod, withAppBuildGradle } = require('expo/config-plugins');

const KEYSTORE = 'bagclip-debug.keystore';

function withKeystoreFile(config) {
  return withDangerousMod(config, [
    'android',
    async (cfg) => {
      const src = path.join(cfg.modRequest.projectRoot, KEYSTORE);
      const dest = path.join(cfg.modRequest.platformProjectRoot, 'app', KEYSTORE);
      fs.copyFileSync(src, dest);
      return cfg;
    },
  ]);
}

function withSigning(config) {
  return withAppBuildGradle(config, (cfg) => {
    let g = cfg.modResults.contents;
    // The generated debug signing config points at debug.keystore; use ours instead.
    // (Same store/key passwords: android / androiddebugkey / android.)
    const before = g;
    g = g.replace(/storeFile file\('debug\.keystore'\)/g, `storeFile file('${KEYSTORE}')`);
    if (g === before && !g.includes(KEYSTORE)) {
      throw new Error('withBagClip: could not find the debug signing config in app/build.gradle');
    }
    cfg.modResults.contents = g;
    return cfg;
  });
}

module.exports = function withBagClip(config) {
  return withSigning(withKeystoreFile(config));
};
