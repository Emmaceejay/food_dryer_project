import { useDevice } from '../state/DeviceContext';
import type { CycleState } from '../types/wire';

// Telemetry is retained on the broker and only republishes while a cycle
// is active (or on a command) — if the device dies mid-cycle (power loss,
// crash) rather than stopping cleanly, the last snapshot can claim
// "running"/"fan on" forever with nothing left to correct it. 3x the
// active-cycle publish cadence (60s) is a generous margin before treating
// "is something currently happening" claims as no longer trustworthy —
// purely informational fields (temps, target, profile) are left as-is.
const STALE_ACTIVITY_MS = 3 * 60_000;

interface TelemetryFreshness {
  isFresh: boolean;
  cycleState: CycleState | undefined;
}

/**
 * Shared "is the device's claimed activity state still trustworthy" check —
 * used by both the Control screen (power toggle/pause/resume) and the
 * Monitor screen (heater/fan on-indicators, elapsed-time drift) so a dead
 * device doesn't read as permanently running forever.
 *
 * Takes `now` from the caller's own `useNow()` rather than calling it
 * internally, so a screen that already ticks `now` for its own timers
 * doesn't end up with two independent 1s intervals running side by side.
 */
export function useTelemetryFreshness(now: number): TelemetryFreshness {
  const { telemetry, telemetryReceivedAtMs } = useDevice();

  const isFresh =
    telemetryReceivedAtMs !== undefined && now - telemetryReceivedAtMs < STALE_ACTIVITY_MS;
  const cycleState = isFresh ? telemetry?.cycle_state : undefined;

  return { isFresh, cycleState };
}
