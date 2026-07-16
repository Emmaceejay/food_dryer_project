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

export const DISCOVERY_ANNOUNCE = 'devices/+/announce';
export const DISCOVERY_STATUS = 'devices/+/status';

/** Extracts the {deviceId} segment from a `devices/{id}/...` topic. */
export function deviceIdFromTopic(topic: string): string | null {
  const match = /^devices\/([^/]+)\//.exec(topic);
  return match ? match[1] : null;
}
