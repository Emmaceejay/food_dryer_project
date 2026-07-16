import { createContext, useContext, useEffect, useState, type ReactNode } from 'react';
import type { AlertEventPayload, AnnouncePayload, TelemetryPayload } from '../types/wire';
import { decodeJson, parseAlertEvent, parseAnnounce, parseTelemetry } from '../mqtt/codec';
import { deviceTopics } from '../mqtt/topics';
import { useConnection } from './ConnectionContext';
import { usePairing } from './PairingContext';

interface DeviceContextValue {
  announce: AnnouncePayload | undefined;
  telemetry: TelemetryPayload | undefined;
  deviceOnline: boolean | undefined;
  /** The most recent alert event received, with a monotonic sequence number so
   *  effects can detect a *new* event even if the payload content repeats. */
  lastAlertEvent: { seq: number; payload: AlertEventPayload } | undefined;
}

const DeviceContext = createContext<DeviceContextValue | undefined>(undefined);

export function DeviceProvider({ children }: { children: ReactNode }) {
  const { client } = useConnection();
  const { config } = usePairing();

  const [announce, setAnnounce] = useState<AnnouncePayload>();
  const [telemetry, setTelemetry] = useState<TelemetryPayload>();
  const [deviceOnline, setDeviceOnline] = useState<boolean>();
  const [lastAlertEvent, setLastAlertEvent] = useState<{ seq: number; payload: AlertEventPayload }>();

  useEffect(() => {
    // Reset live state when the paired device changes so stale data from a
    // previous device never lingers on screen.
    setAnnounce(undefined);
    setTelemetry(undefined);
    setDeviceOnline(undefined);
  }, [config?.deviceId]);

  useEffect(() => {
    if (!config) return;
    const topics = deviceTopics(config.deviceId);
    let seq = 0;

    client.onMessage((topic, payload) => {
      try {
        if (topic === topics.status) {
          setDeviceOnline(new TextDecoder().decode(payload) === 'online');
        } else if (topic === topics.announce) {
          const parsed = parseAnnounce(decodeJson(payload));
          if (parsed) setAnnounce(parsed);
        } else if (topic === topics.telemetry) {
          const parsed = parseTelemetry(decodeJson(payload));
          if (parsed) setTelemetry(parsed);
        } else if (topic === topics.alerts) {
          const parsed = parseAlertEvent(decodeJson(payload));
          if (parsed) setLastAlertEvent({ seq: ++seq, payload: parsed });
        }
      } catch (err) {
        // A parser bug must never take down the MQTT message loop.
        console.error('[device] failed to handle message', topic, err);
      }
    });
  }, [client, config]);

  return (
    <DeviceContext.Provider value={{ announce, telemetry, deviceOnline, lastAlertEvent }}>
      {children}
    </DeviceContext.Provider>
  );
}

export function useDevice(): DeviceContextValue {
  const ctx = useContext(DeviceContext);
  if (!ctx) throw new Error('useDevice must be used within a DeviceProvider');
  return ctx;
}
