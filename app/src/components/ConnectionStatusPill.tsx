import type { ConnState } from '../mqtt/client';
import { Badge } from './Badge';

const LABELS: Record<ConnState, string> = {
  idle: 'Not connected',
  connecting: 'Connecting…',
  connected: 'Connected',
  reconnecting: 'Reconnecting…',
  error: 'Connection error',
};

const TONES: Record<ConnState, 'neutral' | 'good' | 'warning' | 'critical'> = {
  idle: 'neutral',
  connecting: 'warning',
  connected: 'good',
  reconnecting: 'warning',
  error: 'critical',
};

interface ConnectionStatusPillProps {
  state: ConnState;
  /**
   * Device's own LWT-backed `status` topic — reaching the broker over
   * websocket only proves the *browser* is online, not the ESP32. Without
   * this the pill reads "Connected" while the device sits unplugged, since
   * the retained MQTT session/last message can outlive the physical device.
   */
  deviceOnline?: boolean;
}

export function ConnectionStatusPill({ state, deviceOnline }: ConnectionStatusPillProps) {
  if (state === 'connected' && deviceOnline !== true) {
    return (
      <Badge tone={deviceOnline === false ? 'critical' : 'warning'}>
        {deviceOnline === false ? 'Device offline' : 'Checking device…'}
      </Badge>
    );
  }
  return <Badge tone={TONES[state]}>{LABELS[state]}</Badge>;
}
