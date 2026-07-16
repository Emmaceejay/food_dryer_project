export function formatTemp(tempC: number | null | undefined): string {
  if (tempC === null || tempC === undefined) return '—';
  return `${tempC.toFixed(1)}°C`;
}

export function formatPct(pct: number | null | undefined): string {
  if (pct === null || pct === undefined) return '—';
  return `${Math.round(pct)}%`;
}

export function formatRpm(rpm: number): string {
  return rpm < 0 ? 'n/a' : `${rpm} RPM`;
}

export function formatDuration(totalSeconds: number): string {
  const s = Math.max(0, Math.floor(totalSeconds));
  const h = Math.floor(s / 3600);
  const m = Math.floor((s % 3600) / 60);
  const sec = s % 60;
  if (h > 0) return `${h}h ${m}m`;
  if (m > 0) return `${m}m ${sec}s`;
  return `${sec}s`;
}

export function formatDateTime(epochMs: number): string {
  return new Date(epochMs).toLocaleString(undefined, {
    dateStyle: 'medium',
    timeStyle: 'short',
  });
}

export function formatRelativeToNow(epochMs: number, nowMs: number): string {
  const diffSec = Math.round((nowMs - epochMs) / 1000);
  if (diffSec < 5) return 'just now';
  if (diffSec < 60) return `${diffSec}s ago`;
  if (diffSec < 3600) return `${Math.round(diffSec / 60)}m ago`;
  return `${Math.round(diffSec / 3600)}h ago`;
}

const PROFILE_LABELS: Record<string, string> = {
  fruit: 'Fruit',
  vegetable: 'Vegetable',
  meat: 'Meat / Jerky',
  fish: 'Fish',
};

export function formatProfileLabel(profileId: string): string {
  return PROFILE_LABELS[profileId] ?? profileId;
}

const CYCLE_STATE_LABELS: Record<string, string> = {
  idle: 'Idle',
  running: 'Running',
  paused: 'Paused',
  completed: 'Completed',
  stopped: 'Stopped',
  interrupted: 'Interrupted',
};

export function formatCycleState(state: string): string {
  return CYCLE_STATE_LABELS[state] ?? state;
}

const ALERT_LABELS: Record<string, string> = {
  overtemp_cutoff: 'Overtemp cutoff',
  sensor_fault_chamber: 'Chamber sensor fault',
  sensor_fault_inlet: 'Inlet sensor fault',
  fan_stall_fan1: 'Exhaust fan stalled',
  resumed_after_restart: 'Resumed after restart',
  thermal_fuse_tripped: 'Thermal fuse tripped',
  dry_complete: 'Drying complete',
};

export function formatAlertName(alert: string): string {
  return ALERT_LABELS[alert] ?? alert;
}
