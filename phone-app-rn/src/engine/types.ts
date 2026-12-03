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
  /** Asks Android for the Bluetooth permissions; resolves true when granted. */
  requestBluetooth(): Promise<boolean>;
  onChange(cb: (s: Snapshot) => void): () => void;
  onScan(cb: (r: ScanResult) => void): () => void;
}
