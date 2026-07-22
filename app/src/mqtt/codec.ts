// Defensive parsing for every inbound MQTT payload. Firmware is the source of
// truth, but the app must never crash on a malformed/unexpected payload — a
// bad message is logged and dropped, last-known-good state is retained.
import { z } from 'zod';
import type {
  AlertEventPayload,
  AnnouncePayload,
  TelemetryPayload,
} from '../types/wire';

const alertNameSchema = z.enum([
  'overtemp_cutoff',
  'sensor_fault_chamber',
  'sensor_fault_inlet',
  'resumed_after_restart',
  'dry_complete',
]);

const cycleStateSchema = z.enum([
  'idle',
  'running',
  'paused',
  'completed',
  'stopped',
  'interrupted',
]);

const heatPhaseSchema = z.enum(['boost', 'maintain']);

const heaterModeSchema = z.enum(['auto', 'boost', 'power_saver']);

// ArduinoJson v7 serialises NaN as JSON null, so any sensor reading that can
// be NaN on the device side must be treated as nullable here.
const telemetrySchema = z.object({
  ts: z.number(),
  temp_inlet: z.number().nullable().catch(null),
  humidity_inlet: z.number().nullable().catch(null),
  temp_chamber: z.number().nullable().catch(null),
  humidity_chamber: z.number().nullable().catch(null),
  fan1_speed_pct: z.number().catch(0),
  heater1_on: z.boolean().catch(false),
  heater1_duty_pct: z.number().catch(0),
  heater2_on: z.boolean().catch(false),
  heater2_duty_pct: z.number().catch(0),
  heat_phase: heatPhaseSchema.catch('boost'),
  heater_mode: heaterModeSchema.catch('auto'),
  target_temp: z.number(),
  active_profile: z.string(),
  cycle_state: cycleStateSchema.catch('idle'),
  elapsed_sec: z.number(),
  estimated_remaining_sec: z.number(),
  wifi_rssi: z.number().catch(0),
  battery_voltage: z.number().optional(),
  battery_pct: z.number().optional(),
  battery_charging: z.boolean().optional(),
  moisture_delta_gm3: z.number().nullable().catch(null),
  dry_progress_pct: z.number().catch(0),
  dry_done_threshold_gm3: z.number().catch(1.5),
  alerts_active: z.array(alertNameSchema).catch([]),
});

const announceSchema = z.object({
  device_id: z.string(),
  name: z.string(),
  device_type: z.string(),
  firmware: z.string(),
  local_ip: z.string(),
  status: z.literal('online'),
  fan_wiring: z.enum(['relay']),
  capabilities: z.array(z.string()).catch([]),
});

const alertEventSchema = z.object({
  ts: z.number(),
  alert: alertNameSchema,
  state: z.enum(['raised', 'cleared']),
  heater_disabled: z.boolean().catch(false),
});

function safeParse<T>(
  schema: z.ZodType<T>,
  raw: unknown,
  label: string,
): T | null {
  const result = schema.safeParse(raw);
  if (!result.success) {
    console.warn(`[mqtt] malformed ${label} payload, ignoring`, result.error.issues, raw);
    return null;
  }
  return result.data;
}

export function parseTelemetry(raw: unknown): TelemetryPayload | null {
  return safeParse(telemetrySchema, raw, 'telemetry');
}

export function parseAnnounce(raw: unknown): AnnouncePayload | null {
  return safeParse(announceSchema, raw, 'announce');
}

export function parseAlertEvent(raw: unknown): AlertEventPayload | null {
  return safeParse(alertEventSchema, raw, 'alert');
}

/** Parses a UTF-8 JSON payload buffer; returns null on invalid JSON. */
export function decodeJson(payload: Uint8Array): unknown {
  try {
    return JSON.parse(new TextDecoder().decode(payload));
  } catch (err) {
    console.warn('[mqtt] payload was not valid JSON', err);
    return null;
  }
}

/**
 * Parses the `devices/{id}/status` payload — a plain-text LWT value
 * ("online" published on connect, "offline" published by the broker via
 * Last Will if the device drops off ungracefully), not JSON.
 */
export function parseDeviceStatus(payload: Uint8Array): 'online' | 'offline' | null {
  const text = new TextDecoder().decode(payload).trim();
  if (text === 'online' || text === 'offline') return text;
  console.warn('[mqtt] unexpected status payload, ignoring', text);
  return null;
}
