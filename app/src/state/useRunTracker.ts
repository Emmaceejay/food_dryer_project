import { useEffect, useRef } from 'react';
import { useDevice } from './DeviceContext';
import { useConnection } from './ConnectionContext';
import { recordTelemetry } from '../db/repositories/telemetryRepo';
import { recordAlertEvent } from '../db/repositories/alertsRepo';
import { endRun, getOpenRun, startRun } from '../db/repositories/runsRepo';
import { mirrorAlert, mirrorRunEnd, mirrorRunStart, mirrorTelemetry } from '../firebase/cloudMirror';
import { db } from '../db/schema';
import { DEVICE_ID } from '../config/env';
import type { CycleState } from '../types/wire';

const RUNNING_LIKE: CycleState[] = ['running', 'paused'];

/**
 * Watches telemetry `cycle_state` transitions and maintains the local run
 * history: opens a RunRow when a fresh cycle starts, closes it on
 * completion/stop/interruption, and tags every telemetry/alert row written
 * while a run is open with that run's id. The firmware has no concept of a
 * "run id" on the wire, so this is entirely synthesized client-side.
 *
 * Also mirrors every write to Firestore (best-effort, no-ops if Firebase
 * isn't configured) — see firebase/cloudMirror.ts.
 *
 * Mount this once near the app root (it has no visual output).
 */
export function useRunTracker(): void {
  const { telemetry, telemetryReceivedAtMs, lastAlertEvent } = useDevice();
  const { connState } = useConnection();
  const currentRunId = useRef<string | undefined>(undefined);
  const lastCycleState = useRef<CycleState | undefined>(undefined);
  const initialized = useRef(false);

  // Resume tracking an already-open run across a page reload.
  useEffect(() => {
    void getOpenRun().then((run) => {
      currentRunId.current = run?.id;
      initialized.current = true;
    });
  }, []);

  useEffect(() => {
    if (!telemetry || !initialized.current) return;
    const prev = lastCycleState.current;
    const next = telemetry.cycle_state;
    const receivedAtMs = telemetryReceivedAtMs ?? Date.now();

    void (async () => {
      if (next === 'running' && prev !== 'running' && prev !== 'paused') {
        currentRunId.current = await startRun(telemetry.active_profile, telemetry.target_temp);
        if (DEVICE_ID) {
          void mirrorRunStart(DEVICE_ID, currentRunId.current, telemetry.active_profile, telemetry.target_temp);
        }
      } else if (
        prev &&
        RUNNING_LIKE.includes(prev) &&
        (next === 'completed' || next === 'stopped' || next === 'interrupted') &&
        currentRunId.current
      ) {
        await endRun(currentRunId.current, next, telemetry.dry_progress_pct);
        if (DEVICE_ID) void mirrorRunEnd(DEVICE_ID, currentRunId.current, next, telemetry.dry_progress_pct);
        currentRunId.current = undefined;
      }

      if (prev !== next) {
        await db.statusLog.add({ ts: Date.now(), kind: 'cycle_state', value: next });
      }
      lastCycleState.current = next;

      await recordTelemetry(telemetry, receivedAtMs, currentRunId.current);
      if (DEVICE_ID) void mirrorTelemetry(DEVICE_ID, telemetry, currentRunId.current);
    })();
  }, [telemetry, telemetryReceivedAtMs]);

  useEffect(() => {
    if (!lastAlertEvent) return;
    void recordAlertEvent(lastAlertEvent.payload, lastAlertEvent.receivedAtMs, currentRunId.current);
    if (DEVICE_ID) void mirrorAlert(DEVICE_ID, lastAlertEvent.payload, currentRunId.current);
  }, [lastAlertEvent]);

  const lastConnState = useRef(connState);
  useEffect(() => {
    if (lastConnState.current === connState) return;
    lastConnState.current = connState;
    void db.statusLog.add({ ts: Date.now(), kind: 'mqtt_status', value: connState });
  }, [connState]);
}
