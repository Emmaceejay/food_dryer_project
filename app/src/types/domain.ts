// App-level types — not part of the MQTT wire format.

export interface ConnectionConfig {
  mqttHost: string;
  mqttPort: number;
  mqttUseTls: boolean;
  mqttPath: string;
  mqttUser?: string;
  mqttPass?: string;
  deviceId: string;
  authToken?: string;
}

export type RunOutcome = 'completed' | 'stopped' | 'interrupted';

export interface RunSummary {
  id: string;
  startedAt: number;
  endedAt?: number;
  profileId: string;
  targetTemp: number;
  outcome?: RunOutcome;
  finalDryProgressPct?: number;
}
