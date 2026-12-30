// Firmware updates from the phone: the state of the update that is running, for the Settings screen.
import { useEffect, useState } from 'react';
import { engine } from '../engine';
import type { FirmwareProgress, FirmwareState } from '../engine/types';

const IDLE: FirmwareProgress = { state: 'idle', sent: 0, total: 0, message: null };

/** States in which the update is still going and can be cancelled. */
export const RUNNING: FirmwareState[] = ['reading', 'erasing', 'sending', 'finishing'];

/** Sentence for the progress card. */
export function progressLabel(p: FirmwareProgress): string {
  switch (p.state) {
    case 'reading':
      return 'Checking the file…';
    case 'erasing':
      return 'Getting the clip ready…';
    case 'sending':
      return p.total > 0 ? `Sending… ${Math.floor((p.sent / p.total) * 100)}%` : 'Sending…';
    case 'finishing':
      return 'Checking the new firmware…';
    case 'done':
      return 'Done. The clip is restarting with the new firmware.';
    case 'cancelled':
      return 'Cancelled. The clip keeps the firmware it has.';
    case 'failed':
      return p.message ?? 'The update didn’t work. The clip keeps the firmware it has.';
    default:
      return '';
  }
}

/** Latest progress of the update, from the native engine. */
export function useFirmwareUpdate(): FirmwareProgress {
  const [progress, setProgress] = useState<FirmwareProgress>(IDLE);
  useEffect(() => engine.onFirmware(setProgress), []);
  return progress;
}
