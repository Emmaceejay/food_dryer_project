import { db, type RunRow } from '../schema';
import type { RunOutcome } from '../../types/domain';

export function startRun(profileId: string, targetTemp: number): Promise<string> {
  const run: RunRow = {
    id: crypto.randomUUID(),
    startedAt: Date.now(),
    profileId,
    targetTemp,
  };
  return db.runs.add(run).then(() => run.id);
}

export async function endRun(
  runId: string,
  outcome: RunOutcome,
  finalDryProgressPct: number,
): Promise<void> {
  await db.runs.update(runId, { endedAt: Date.now(), outcome, finalDryProgressPct });
}

export function listRuns() {
  return db.runs.orderBy('startedAt').reverse().toArray();
}

export function getRun(runId: string) {
  return db.runs.get(runId);
}

/** The run currently in progress, if any (no `endedAt` set). */
export async function getOpenRun(): Promise<RunRow | undefined> {
  return db.runs.filter((r) => r.endedAt === undefined).first();
}
