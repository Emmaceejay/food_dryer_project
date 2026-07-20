import { db } from '../schema';
import type { AlertEventPayload } from '../../types/wire';

/**
 * `receivedAtMs` must be the app's own wall-clock reception time (epoch ms),
 * not derived from `payload.ts` — see telemetryRepo.ts / DeviceContext.tsx
 * for why the device's own `ts` field can't be used as an epoch timestamp.
 */
export async function recordAlertEvent(
  payload: AlertEventPayload,
  receivedAtMs: number,
  runId: string | undefined,
): Promise<void> {
  await db.alerts.add({
    ts: receivedAtMs,
    alert: payload.alert,
    state: payload.state,
    heaterDisabled: payload.heater_disabled,
    runId,
  });
}

export function alertsForRun(runId: string) {
  return db.alerts.where('runId').equals(runId).sortBy('ts');
}

export function recentAlerts(limit: number) {
  return db.alerts.orderBy('ts').reverse().limit(limit).toArray();
}
