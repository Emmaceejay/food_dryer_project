import { createContext, useContext, useEffect, useState, type ReactNode } from 'react';
import type { AlertEventPayload, AnnouncePayload, TelemetryPayload } from '../types/wire';
import { decodeJson, parseAlertEvent, parseAnnounce, parseDeviceStatus, parseTelemetry } from '../mqtt/codec';
import { deviceTopics } from '../mqtt/topics';
import { setLocalIp } from '../mqtt/localApi';
import { DEVICE_ID } from '../config/env';
import { useConnection } from './ConnectionContext';

interface DeviceContextValue {
  announce: AnnouncePayload | undefined;
  telemetry: TelemetryPayload | undefined;
  /**
   * Wall-clock time this app instance received the current `telemetry`
   * (epoch ms). The device's own `telemetry.ts` field is seconds-since-boot
   * (`millis()/1000`), NOT epoch time — the ESP32 has no RTC/NTP sync — so
   * anything needing an absolute timestamp (drift calculations, chart axes,
   * Dexie row timestamps) must use this, never `telemetry.ts` directly.
   */
  telemetryReceivedAtMs: number | undefined;
  /** The most recent alert event received, with a monotonic sequence number so
   *  effects can detect a *new* event even if the payload content repeats. */
  lastAlertEvent: { seq: number; payload: AlertEventPayload; receivedAtMs: number } | undefined;
  /**
   * Device's own retained `status` topic — "online" (published on connect)
   * or "offline" (the broker's Last Will, fired when the device drops off
   * ungracefully, e.g. powered down). `undefined` until the retained value
   * has actually been delivered post-subscribe — never assume online just
   * because the browser's MQTT websocket is connected.
   */
  deviceOnline: boolean | undefined;
}

const DeviceContext = createContext<DeviceContextValue | undefined>(undefined);

export function DeviceProvider({ children }: { children: ReactNode }) {
  const { client, connState } = useConnection();

  const [announce, setAnnounce] = useState<AnnouncePayload>();
  const [telemetry, setTelemetry] = useState<TelemetryPayload>();
  const [telemetryReceivedAtMs, setTelemetryReceivedAtMs] = useState<number>();
  const [deviceOnline, setDeviceOnline] = useState<boolean>();
  const [lastAlertEvent, setLastAlertEvent] = useState<{
    seq: number;
    payload: AlertEventPayload;
    receivedAtMs: number;
  }>();

  useEffect(() => {
    if (!DEVICE_ID) return;
    const topics = deviceTopics(DEVICE_ID);
    let seq = 0;

    client.onMessage((topic, payload) => {
      try {
        if (topic === topics.status) {
          const status = parseDeviceStatus(payload);
          if (status) setDeviceOnline(status === 'online');
        } else if (topic === topics.announce) {
          const parsed = parseAnnounce(decodeJson(payload));
          if (parsed) {
            setAnnounce(parsed);
            setLocalIp(parsed.local_ip);
          }
        } else if (topic === topics.telemetry) {
          const parsed = parseTelemetry(decodeJson(payload));
          if (parsed) {
            setTelemetry(parsed);
            setTelemetryReceivedAtMs(Date.now());
          }
        } else if (topic === topics.alerts) {
          const parsed = parseAlertEvent(decodeJson(payload));
          if (parsed) setLastAlertEvent({ seq: ++seq, payload: parsed, receivedAtMs: Date.now() });
        }
      } catch (err) {
        // A parser bug must never take down the MQTT message loop.
        console.error('[device] failed to handle message', topic, err);
      }
    });
  }, [client]);

  // The broker only redelivers the retained status on a fresh subscribe, so
  // once our own websocket drops we can no longer vouch for the last value —
  // treat it as unknown until the next connection resubscribes and the
  // retained (or LWT) message arrives again.
  useEffect(() => {
    if (connState !== 'connected') setDeviceOnline(undefined);
  }, [connState]);

  return (
    <DeviceContext.Provider
      value={{ announce, telemetry, telemetryReceivedAtMs, lastAlertEvent, deviceOnline }}
    >
      {children}
    </DeviceContext.Provider>
  );
}

export function useDevice(): DeviceContextValue {
  const ctx = useContext(DeviceContext);
  if (!ctx) throw new Error('useDevice must be used within a DeviceProvider');
  return ctx;
}
