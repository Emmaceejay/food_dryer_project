import { db } from '../schema';
import type { AlertEventPayload } from '../../types/wire';

export async function recordAlertEvent(payload: AlertEventPayload, runId: string | undefined): Promise<void> {
  await db.alerts.add({
    ts: payload.ts * 1000,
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
