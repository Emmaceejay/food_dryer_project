import { db, type TelemetryRow } from '../schema';
import type { TelemetryPayload } from '../../types/wire';

export function toTelemetryRow(payload: TelemetryPayload, runId: string | undefined): TelemetryRow {
  return {
    ts: payload.ts * 1000,
    runId,
    tempInlet: payload.temp_inlet,
    humidityInlet: payload.humidity_inlet,
    tempChamber: payload.temp_chamber,
    humidityChamber: payload.humidity_chamber,
    fan1SpeedPct: payload.fan1_speed_pct,
    fan1Rpm: payload.fan1_rpm,
    heater1On: payload.heater1_on,
    heater1DutyPct: payload.heater1_duty_pct,
    heater2On: payload.heater2_on,
    heater2DutyPct: payload.heater2_duty_pct,
    heatPhase: payload.heat_phase,
    targetTemp: payload.target_temp,
    activeProfile: payload.active_profile,
    cycleState: payload.cycle_state,
    moistureDeltaGm3: payload.moisture_delta_gm3,
    dryProgressPct: payload.dry_progress_pct,
    batteryVoltage: payload.battery_voltage,
    wifiRssi: payload.wifi_rssi,
  };
}

export async function recordTelemetry(payload: TelemetryPayload, runId: string | undefined): Promise<void> {
  await db.telemetry.add(toTelemetryRow(payload, runId));
}

export function telemetryForRun(runId: string) {
  return db.telemetry.where('runId').equals(runId).sortBy('ts');
}

export function recentTelemetry(limit: number) {
  return db.telemetry.orderBy('ts').reverse().limit(limit).toArray();
}
