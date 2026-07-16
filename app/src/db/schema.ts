import Dexie, { type EntityTable } from 'dexie';
import type { AlertName, AlertState, CycleState, HeatPhase } from '../types/wire';
import type { RunOutcome } from '../types/domain';

export interface TelemetryRow {
  id?: number;
  ts: number; // ms epoch (device `ts` seconds × 1000)
  runId?: string;
  tempInlet: number | null;
  humidityInlet: number | null;
  tempChamber: number | null;
  humidityChamber: number | null;
  fan1SpeedPct: number;
  fan1Rpm: number;
  heater1On: boolean;
  heater1DutyPct: number;
  heater2On: boolean;
  heater2DutyPct: number;
  heatPhase: HeatPhase;
  targetTemp: number;
  activeProfile: string;
  cycleState: CycleState;
  moistureDeltaGm3: number | null;
  dryProgressPct: number;
  batteryVoltage?: number;
  wifiRssi: number;
}

export interface RunRow {
  id: string; // client-generated uuid — firmware never publishes a batch id
  startedAt: number;
  endedAt?: number;
  profileId: string;
  targetTemp: number;
  outcome?: RunOutcome;
  finalDryProgressPct?: number;
}

export interface AlertRow {
  id?: number;
  ts: number;
  alert: AlertName;
  state: AlertState;
  heaterDisabled: boolean;
  runId?: string;
}

export type StatusLogKind = 'cycle_state' | 'device_status' | 'mqtt_status';

export interface StatusLogRow {
  id?: number;
  ts: number;
  kind: StatusLogKind;
  value: string;
}

export interface SettingsRow {
  id: 1; // singleton row — single-device app
  mqttHost: string;
  mqttPort: number;
  mqttUseTls: boolean;
  mqttPath: string;
  mqttUser?: string;
  mqttPass?: string;
  deviceId: string;
  authToken?: string;
}

export class DryerDb extends Dexie {
  telemetry!: EntityTable<TelemetryRow, 'id'>;
  runs!: EntityTable<RunRow, 'id'>;
  alerts!: EntityTable<AlertRow, 'id'>;
  statusLog!: EntityTable<StatusLogRow, 'id'>;
  settings!: EntityTable<SettingsRow, 'id'>;

  constructor() {
    super('dsgv_food_dryer');
    this.version(1).stores({
      telemetry: '++id, ts, runId',
      runs: 'id, startedAt, outcome',
      alerts: '++id, ts, alert, runId',
      statusLog: '++id, ts, kind',
      settings: 'id',
    });
  }
}

export const db = new DryerDb();
