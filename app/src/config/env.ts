// Broker + device identity — both fixed at build time via app/.env (see
// app/.env.example), never exposed as editable fields in the app UI. This
// app talks to exactly one dryer; there is nothing to pair or configure
// at runtime.

import { envString } from './envVar';

export interface BrokerConfig {
  mqttHost: string;
  mqttPort: number;
  mqttUseTls: boolean;
  mqttPath: string;
  mqttUser?: string;
  mqttPass?: string;
}

const FALLBACK_BROKER: BrokerConfig = {
  mqttHost: 'broker.hivemq.com',
  mqttPort: 8884,
  mqttUseTls: true,
  mqttPath: '/mqtt',
};

export const BROKER_CONFIG: BrokerConfig = {
  mqttHost: envString('VITE_MQTT_HOST') ?? FALLBACK_BROKER.mqttHost,
  mqttPort: Number(envString('VITE_MQTT_PORT') ?? FALLBACK_BROKER.mqttPort),
  mqttUseTls: (envString('VITE_MQTT_USE_TLS') ?? String(FALLBACK_BROKER.mqttUseTls)) === 'true',
  mqttPath: envString('VITE_MQTT_PATH') ?? FALLBACK_BROKER.mqttPath,
  mqttUser: envString('VITE_MQTT_USER'),
  mqttPass: envString('VITE_MQTT_PASS'),
};

/** The one dryer this app instance talks to — set once at build time. */
export const DEVICE_ID = envString('VITE_DEVICE_ID') ?? '';

/**
 * Printed to the device's serial console at boot. Required for the local
 * HTTP control API (see mqtt/localApi.ts) — that endpoint has no broker
 * sitting in front of it gating access, so the token is mandatory there,
 * unlike MQTT where reaching the topic at all already requires broker
 * credentials.
 */
export const AUTH_TOKEN = envString('VITE_AUTH_TOKEN') ?? '';
