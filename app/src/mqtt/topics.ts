export function topicBase(deviceId: string): string {
  return `devices/${deviceId}`;
}

export function deviceTopics(deviceId: string) {
  const base = topicBase(deviceId);
  return {
    status: `${base}/status`,
    announce: `${base}/announce`,
    telemetry: `${base}/telemetry`,
    alerts: `${base}/alerts`,
    command: `${base}/command`,
    config: `${base}/config`,
  };
}

// Wildcard subscriptions the app stays on permanently — see client.ts.
// There's no fixed device id anymore: whichever board is actually
// flashed/running announces itself, and the app follows it.
export const WILDCARD_TOPICS = [
  'devices/+/status',
  'devices/+/announce',
  'devices/+/telemetry',
  'devices/+/alerts',
];

export type TopicKind = 'status' | 'announce' | 'telemetry' | 'alerts';

/** Extracts the {deviceId} segment and topic kind from a `devices/{id}/{kind}` topic. */
export function parseDeviceTopic(topic: string): { deviceId: string; kind: TopicKind } | null {
  const match = /^devices\/([^/]+)\/(status|announce|telemetry|alerts)$/.exec(topic);
  if (!match) return null;
  return { deviceId: match[1], kind: match[2] as TopicKind };
}
