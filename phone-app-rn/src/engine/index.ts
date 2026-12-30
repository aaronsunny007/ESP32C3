// The real engine on Android: the Kotlin module in modules/clip-engine.
import { PermissionsAndroid, Platform } from 'react-native';
import { requireNativeModule, type EventSubscription } from 'expo-modules-core';
import type { Engine, FirmwareProgress, ScanResult, Snapshot } from './types';

type NativeEngine = Omit<Engine, 'onChange' | 'onScan' | 'onFirmware' | 'requestBluetooth'> & {
  addListener(event: 'onChange', cb: (s: Snapshot) => void): EventSubscription;
  addListener(event: 'onScan', cb: (r: ScanResult) => void): EventSubscription;
  addListener(event: 'onUpdate', cb: (p: FirmwareProgress) => void): EventSubscription;
};

const native = requireNativeModule<NativeEngine>('ClipEngine');

async function requestBluetooth(): Promise<boolean> {
  const P = PermissionsAndroid.PERMISSIONS;
  const wanted =
    Number(Platform.Version) >= 31
      ? [P.BLUETOOTH_SCAN, P.BLUETOOTH_CONNECT]
      : [P.ACCESS_FINE_LOCATION];
  const result = await PermissionsAndroid.requestMultiple(wanted);
  native.refresh();
  return wanted.every((p) => result[p] === PermissionsAndroid.RESULTS.GRANTED);
}

async function requestNotifications(): Promise<boolean> {
  if (Number(Platform.Version) < 33) return true;   // before Android 13 it is allowed by default
  const result = await PermissionsAndroid.request('android.permission.POST_NOTIFICATIONS' as Parameters<typeof PermissionsAndroid.request>[0]);
  return result === PermissionsAndroid.RESULTS.GRANTED;
}

export const engine: Engine = {
  getSnapshot: () => native.getSnapshot(),
  refresh: () => native.refresh(),
  startScan: () => native.startScan(),
  stopScan: () => native.stopScan(),
  forget: () => native.forget(),
  ring: (on) => native.ring(on),
  saveSettings: (text) => native.saveSettings(text),
  openMusicAccess: () => native.openMusicAccess(),
  openAppInfo: () => native.openAppInfo(),
  openBatterySettings: () => native.openBatterySettings(),
  enableBluetooth: () => native.enableBluetooth(),
  openBluetoothSettings: () => native.openBluetoothSettings(),
  openLocationSettings: () => native.openLocationSettings(),
  openUrl: (url) => native.openUrl(url),
  inspectFirmware: (uri) => native.inspectFirmware(uri),
  startFirmwareUpdate: (uri) => native.startFirmwareUpdate(uri),
  cancelFirmwareUpdate: () => native.cancelFirmwareUpdate(),
  requestBluetooth,
  getReminders: () => native.getReminders(),
  addReminder: (atMs, text, repeatMin, sound) => native.addReminder(atMs, text, repeatMin, sound),
  removeReminder: (id) => native.removeReminder(id),
  canScheduleExact: () => native.canScheduleExact(),
  openExactAlarmSettings: () => native.openExactAlarmSettings(),
  requestNotifications,
  onChange: (cb) => {
    const sub = native.addListener('onChange', cb);
    return () => sub.remove();
  },
  onScan: (cb) => {
    const sub = native.addListener('onScan', cb);
    return () => sub.remove();
  },
  onFirmware: (cb) => {
    const sub = native.addListener('onUpdate', cb);
    return () => sub.remove();
  },
};

export const isDemo = false;
