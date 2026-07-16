import { db } from './schema';

// Raw telemetry is high-frequency (~30s cadence) but low-value long-term —
// 30 days is ~86k rows, trivial for IndexedDB, plenty for recent-run review.
// runs/alerts/statusLog are tiny and kept indefinitely (that's the actual
// history a user reviews later) — only the time-series is pruned.
const TELEMETRY_RETENTION_DAYS = 30;
const PRUNE_INTERVAL_MS = 24 * 60 * 60 * 1000;

export async function pruneTelemetry(): Promise<number> {
  const cutoff = Date.now() - TELEMETRY_RETENTION_DAYS * 86_400_000;
  return db.telemetry.where('ts').below(cutoff).delete();
}

let pruneTimer: ReturnType<typeof setInterval> | undefined;

/** Call once at app startup. Prunes immediately, then every 24h while the tab stays open. */
export function startRetentionSchedule(): void {
  void pruneTelemetry();
  if (pruneTimer) clearInterval(pruneTimer);
  pruneTimer = setInterval(() => void pruneTelemetry(), PRUNE_INTERVAL_MS);
}
