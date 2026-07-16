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

export function ConnectionStatusPill({ state }: { state: ConnState }) {
  return <Badge tone={TONES[state]}>{LABELS[state]}</Badge>;
}
