// Mirrors telemetry/runs/alerts into Firestore as they arrive over MQTT.
// One-way and best-effort: every call is fire-and-forget from the caller's
// point of view (never throws), and no-ops entirely if Firebase isn't
// configured (see config/firebase.ts). The app never reads from Firestore —
// Dexie/IndexedDB remains the source of truth for everything rendered in
// the History screen; this is purely an off-device copy.
//
// Layout mirrors the MQTT topic structure for consistency:
//   devices/{deviceId}/telemetry/{autoId}
//   devices/{deviceId}/runs/{runId}        (runId matches the local Dexie run id)
//   devices/{deviceId}/alerts/{autoId}

import { addDoc, collection, doc, serverTimestamp, setDoc } from 'firebase/firestore';
import { firebaseEnabled, firestore } from '../config/firebase';
import type { AlertEventPayload, TelemetryPayload } from '../types/wire';
import type { RunOutcome } from '../types/domain';

function warn(action: string, err: unknown): void {
  console.warn(`[firebase] ${action} failed`, err);
}

export async function mirrorTelemetry(
  deviceId: string,
  payload: TelemetryPayload,
  runId: string | undefined,
): Promise<void> {
  if (!firebaseEnabled || !firestore) return;
  try {
    await addDoc(collection(firestore, 'devices', deviceId, 'telemetry'), {
      ...payload,
      runId: runId ?? null,
      recordedAt: serverTimestamp(),
    });
  } catch (err) {
    warn('telemetry mirror', err);
  }
}

export async function mirrorRunStart(
  deviceId: string,
  runId: string,
  profileId: string,
  targetTemp: number,
): Promise<void> {
  if (!firebaseEnabled || !firestore) return;
  try {
    await setDoc(doc(firestore, 'devices', deviceId, 'runs', runId), {
      startedAt: serverTimestamp(),
      profileId,
      targetTemp,
    });
  } catch (err) {
    warn('run-start mirror', err);
  }
}

export async function mirrorRunEnd(
  deviceId: string,
  runId: string,
  outcome: RunOutcome,
  finalDryProgressPct: number,
): Promise<void> {
  if (!firebaseEnabled || !firestore) return;
  try {
    await setDoc(
      doc(firestore, 'devices', deviceId, 'runs', runId),
      { endedAt: serverTimestamp(), outcome, finalDryProgressPct },
      { merge: true },
    );
  } catch (err) {
    warn('run-end mirror', err);
  }
}

export async function mirrorAlert(
  deviceId: string,
  payload: AlertEventPayload,
  runId: string | undefined,
): Promise<void> {
  if (!firebaseEnabled || !firestore) return;
  try {
    await addDoc(collection(firestore, 'devices', deviceId, 'alerts'), {
      ...payload,
      runId: runId ?? null,
      recordedAt: serverTimestamp(),
    });
  } catch (err) {
    warn('alert mirror', err);
  }
}
