// Client-side data export — no backend involved. Reads straight out of
// Dexie/IndexedDB and triggers a browser download via an object URL.

import { db, type TelemetryRow } from '../db/schema';

function download(filename: string, content: string, mimeType: string): void {
  const blob = new Blob([content], { type: mimeType });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  a.click();
  URL.revokeObjectURL(url);
}

function timestampForFilename(): string {
  return new Date().toISOString().replace(/[:.]/g, '-');
}

/** Dumps every stored run/telemetry/alert row as a single JSON file. */
export async function exportAllDataAsJson(): Promise<void> {
  const [runs, telemetry, alerts] = await Promise.all([
    db.runs.toArray(),
    db.telemetry.toArray(),
    db.alerts.toArray(),
  ]);
  const payload = { exportedAt: new Date().toISOString(), runs, telemetry, alerts };
  download(`food-dryer-data-${timestampForFilename()}.json`, JSON.stringify(payload, null, 2), 'application/json');
}

const CSV_COLUMNS: { key: keyof TelemetryRow; header: string }[] = [
  { key: 'ts', header: 'timestamp' },
  { key: 'tempInlet', header: 'temp_inlet_c' },
  { key: 'humidityInlet', header: 'moisture_inlet_pct' },
  { key: 'tempChamber', header: 'temp_chamber_c' },
  { key: 'humidityChamber', header: 'moisture_chamber_pct' },
  { key: 'fan1SpeedPct', header: 'fan_speed_pct' },
  { key: 'fan1Rpm', header: 'fan_rpm' },
  { key: 'heater1On', header: 'heater_power_saver_on' },
  { key: 'heater1DutyPct', header: 'heater_power_saver_duty_pct' },
  { key: 'heater2On', header: 'heater_boost_on' },
  { key: 'heater2DutyPct', header: 'heater_boost_duty_pct' },
  { key: 'heatPhase', header: 'heat_phase' },
  { key: 'targetTemp', header: 'target_temp_c' },
  { key: 'activeProfile', header: 'profile' },
  { key: 'cycleState', header: 'cycle_state' },
  { key: 'dryProgressPct', header: 'dry_progress_pct' },
  { key: 'batteryVoltage', header: 'battery_voltage' },
];

function toCsvCell(value: unknown): string {
  if (value === null || value === undefined) return '';
  const str = value instanceof Date ? value.toISOString() : String(value);
  return /[",\n]/.test(str) ? `"${str.replace(/"/g, '""')}"` : str;
}

/** Exports one run's telemetry as a CSV, suitable for spreadsheet analysis. */
export function exportRunTelemetryAsCsv(runLabel: string, rows: TelemetryRow[]): void {
  const header = CSV_COLUMNS.map((c) => c.header).join(',');
  const lines = rows.map((row) => CSV_COLUMNS.map((c) => toCsvCell(row[c.key])).join(','));
  download(`${runLabel}-telemetry-${timestampForFilename()}.csv`, [header, ...lines].join('\n'), 'text/csv');
}
