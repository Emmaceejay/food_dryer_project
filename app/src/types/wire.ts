// Mirrors the firmware's MQTT JSON wire schema exactly (src/MqttManager.cpp).
// Keep this file in sync with the firmware if the schema ever changes.

export type CycleState =
  | 'idle'
  | 'running'
  | 'paused'
  | 'completed'
  | 'stopped'
  | 'interrupted';

export type HeatPhase = 'boost' | 'maintain';

/** User-selectable phase lock — see firmware main.cpp evaluateHeatPhase(). */
export type HeaterMode = 'auto' | 'boost' | 'power_saver';

export type AlertName =
  | 'overtemp_cutoff'
  | 'sensor_fault_chamber'
  | 'sensor_fault_inlet'
  | 'resumed_after_restart'
  | 'dry_complete';

export type AlertState = 'raised' | 'cleared';

export type ProfileId = 'fruit' | 'vegetable' | 'meat' | 'fish' | string;

export type FanWiring = 'relay';

export interface AnnouncePayload {
  device_id: string;
  name: string;
  device_type: string;
  firmware: string;
  local_ip: string;
  status: 'online';
  fan_wiring: FanWiring;
  capabilities: string[];
}

export interface TelemetryPayload {
  ts: number;
  temp_inlet: number | null;
  humidity_inlet: number | null;
  temp_chamber: number | null;
  humidity_chamber: number | null;
  fan1_speed_pct: number;
  heater1_on: boolean;
  heater1_duty_pct: number;
  heater2_on: boolean;
  heater2_duty_pct: number;
  heat_phase: HeatPhase;
  heater_mode: HeaterMode;
  target_temp: number;
  active_profile: ProfileId;
  cycle_state: CycleState;
  elapsed_sec: number;
  estimated_remaining_sec: number;
  wifi_rssi: number;
  battery_voltage?: number;
  battery_pct?: number;
  battery_charging?: boolean;
  moisture_delta_gm3: number | null;
  dry_progress_pct: number;
  dry_done_threshold_gm3: number;
  alerts_active: AlertName[];
}

export interface AlertEventPayload {
  ts: number;
  alert: AlertName;
  state: AlertState;
  heater_disabled: boolean;
}

export interface CustomProfilePayload {
  id: string;
  label: string;
  target_temp: number;
  food_category?: 'meat' | 'fish';
  fan1_speed_pct?: number;
  duration_hours_min?: number;
  duration_hours_max?: number;
  dry_done_threshold_gm3?: number;
}

export interface CommandPayload {
  set_target_temp?: number;
  set_profile?: ProfileId;
  fan1_mode?: 'auto' | 'manual';
  fan1_speed_pct?: number;
  heater_override?: 'force_off' | 'auto';
  heater_mode?: HeaterMode;
  cycle_action?: 'start' | 'pause' | 'resume' | 'stop';
  ack_alerts?: boolean;
}

export interface ConfigPayload {
  auth_token: string;
  mqtt_host?: string;
  mqtt_port?: number;
  mqtt_use_tls?: boolean;
  mqtt_user?: string;
  mqtt_pass?: string;
  custom_profile?: CustomProfilePayload;
}
