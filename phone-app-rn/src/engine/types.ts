// What the native engine (modules/clip-engine, ClipEngineModule.kt) reports.
export type Phase =
  | 'unset' // no clip saved yet
  | 'noperm' // Bluetooth permission missing
  | 'btoff'
  | 'searching' // waiting for the saved clip to come in range
  | 'connecting'
  | 'pairing' // the phone is asking for the PIN
  | 'pairfail'
  | 'connected'
  | 'asleep' // saved clip asleep or out of range
  | 'error';

export type Snapshot = {
  phase: Phase;
  /** The engine's own sentence for the state, e.g. "Pairing: type the PIN shown on the clip". */
  stateText: string;
  /** False when the clip connects but its tap pad can't be switched on (older firmware). */
  tapsAvailable: boolean;
  address: string | null;
  scanning: boolean;
  /** Raw Settings characteristic: "brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2". */
  settings: string | null;
  /** Raw Status characteristic: "fw=3.2.0\nmode=ble\nbat=80\n...". */
  status: string | null;
  bluetoothGranted: boolean;
  mediaGranted: boolean;
  listenerRunning: boolean;
  batteryUnrestricted: boolean;
  locationNeeded: boolean;
  sdkInt: number;
  hasTrack: boolean;
  title: string;
  artist: string;
  app: string;
  next: string;
  playing: boolean;
  posMs: number;
  /** Date.now() when posMs was true. */
  stampMs: number;
  durMs: number;
  /** Base64 of the clip's 128-byte thumbnail; "" = no art. */
  art: string;
};

export type ScanResult = {
  result: 'found' | 'timeout' | 'failed' | 'btoff' | 'location' | 'noperm';
  detail: string | null;
};

/** A reminder the user set in the app; it goes off on the phone and on the clip. */
export type Reminder = {
  id: number;
  /** When it is due, as Date.now()-style milliseconds. */
  atMs: number;
  /** Plain ASCII, at most 24 characters (the clip's font). */
  text: string;
  /** 0 = once; otherwise it comes back every this many minutes. */
  repeatMin: number;
  /** Whether the clip beeps when it is due. */
  sound: boolean;
};

/** A firmware file that passed the checks (see FirmwareUpdate.kt). */
export type FirmwareInfo = {
  /** The version the file is, e.g. "3.5.0". */
  version: string;
  /** Which screen it is for: "ssd1306" (0.96") or "sh1106" (1.3"). */
  oled: string;
  size: number;
};

export type FirmwareState = 'idle' | 'reading' | 'erasing' | 'sending' | 'finishing' | 'done' | 'failed' | 'cancelled';

export type FirmwareProgress = {
  state: FirmwareState;
  sent: number;
  total: number;
  /** For failed: what went wrong, in plain words. Null otherwise. */
  message: string | null;
};

export interface Engine {
  getSnapshot(): Snapshot;
  refresh(): void;
  startScan(): void;
  stopScan(): void;
  forget(): void;
  ring(on: boolean): boolean;
  saveSettings(text: string): boolean;
  openMusicAccess(): boolean;
  openAppInfo(): boolean;
  openBatterySettings(): boolean;
  enableBluetooth(): boolean;
  openBluetoothSettings(): boolean;
  openLocationSettings(): boolean;
  openUrl(url: string): boolean;
  /** Upcoming reminders, soonest first. */
  getReminders(): Reminder[];
  /** Null when the list is full (8) or the time is already past. */
  addReminder(atMs: number, text: string, repeatMin: number, sound: boolean): Reminder | null;
  removeReminder(id: number): boolean;
  /** False on Android 12+ until the user allows exact alarms; reminders can then be a few minutes late. */
  canScheduleExact(): boolean;
  openExactAlarmSettings(): boolean;
  /** Asks for permission to show notifications (Android 13+); resolves true when allowed. */
  requestNotifications(): Promise<boolean>;
  /** Asks Android for the Bluetooth permissions; resolves true when granted. */
  requestBluetooth(): Promise<boolean>;
  /** Reads a firmware file the user picked; rejects with a sentence if it isn't a Bag Clip image. */
  inspectFirmware(uri: string): Promise<FirmwareInfo>;
  /** Starts sending the file to the clip. Progress comes through onFirmware. */
  startFirmwareUpdate(uri: string): boolean;
  cancelFirmwareUpdate(): boolean;
  onChange(cb: (s: Snapshot) => void): () => void;
  onScan(cb: (r: ScanResult) => void): () => void;
  onFirmware(cb: (p: FirmwareProgress) => void): () => void;
}
