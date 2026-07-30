import mqtt, { type MqttClient } from 'mqtt';
import type { BrokerConfig } from '../config/env';
import { WILDCARD_TOPICS, parseDeviceTopic, type TopicKind } from './topics';
import { parseDeviceStatus } from './codec';

export type ConnState = 'idle' | 'connecting' | 'connected' | 'reconnecting' | 'error';

type MessageHandler = (kind: TopicKind, payload: Uint8Array) => void;
type StateHandler = (state: ConnState) => void;
type DeviceHandler = (deviceId: string | undefined) => void;

const INITIAL_BACKOFF_MS = 1000;
const MAX_BACKOFF_MS = 30_000;

/**
 * Thin wrapper around mqtt.js with a controllable exponential backoff
 * (mqtt.js's built-in `reconnectPeriod` is a fixed interval, not exponential),
 * so the UI can reflect a meaningful connection state.
 *
 * Device auto-detection: there is no fixed device id configured anywhere —
 * this stays subscribed to `devices/+/...` wildcards permanently and tracks
 * whichever board is actually running as "the current device". Because a
 * previously-used board's retained messages can still be sitting on the
 * broker (see WILDCARD_TOPICS), a device only becomes "current" when it
 * reports itself online — a stale retained "online"/"offline" from a board
 * that's since been reflashed for something else never overrides the one
 * that's actually running right now. See handleDeviceTopic().
 */
export class DryerMqttClient {
  private client?: MqttClient;
  private backoffMs = INITIAL_BACKOFF_MS;
  private reconnectTimer?: ReturnType<typeof setTimeout>;
  private state: ConnState = 'idle';
  private stateListeners = new Set<StateHandler>();
  private messageHandler?: MessageHandler;
  private deviceListeners = new Set<DeviceHandler>();
  private lastConfig?: BrokerConfig;
  private userDisconnected = false;
  private currentDeviceId?: string;

  getState(): ConnState {
    return this.state;
  }

  getDeviceId(): string | undefined {
    return this.currentDeviceId;
  }

  onState(fn: StateHandler): () => void {
    this.stateListeners.add(fn);
    return () => this.stateListeners.delete(fn);
  }

  /** Fires immediately with the current value, then again on every change. */
  onDeviceChange(fn: DeviceHandler): () => void {
    this.deviceListeners.add(fn);
    fn(this.currentDeviceId);
    return () => this.deviceListeners.delete(fn);
  }

  onMessage(fn: MessageHandler): void {
    this.messageHandler = fn;
  }

  connect(cfg: BrokerConfig): void {
    this.userDisconnected = false;
    this.lastConfig = cfg;
    this.openConnection(cfg);
  }

  disconnect(): void {
    this.userDisconnected = true;
    if (this.reconnectTimer) clearTimeout(this.reconnectTimer);
    this.client?.end(true);
    this.setState('idle');
  }

  /**
   * Manual "refresh": tears down and re-opens the connection right away.
   * Re-subscribing re-delivers every retained message (status, announce,
   * telemetry, alerts) immediately, instead of waiting for the device's
   * own next publish — the fastest way to force fresh data into view.
   */
  reconnectNow(): void {
    if (!this.lastConfig) return;
    if (this.reconnectTimer) clearTimeout(this.reconnectTimer);
    this.client?.end(true);
    this.backoffMs = INITIAL_BACKOFF_MS;
    this.openConnection(this.lastConfig);
  }

  publish(topic: string, payload: object): void {
    this.client?.publish(topic, JSON.stringify(payload), { qos: 1 });
  }

  private openConnection(cfg: BrokerConfig): void {
    const proto = cfg.mqttUseTls ? 'wss' : 'ws';
    const path = cfg.mqttPath || '/mqtt';
    const url = `${proto}://${cfg.mqttHost}:${cfg.mqttPort}${path}`;
    this.setState('connecting');

    // Tear down any previous client's socket (e.g. from React StrictMode's
    // dev-mode double-invoke of the connect effect). Deliberately NOT
    // calling removeAllListeners() here: a still-connecting client's
    // internal connack-timeout timer isn't cancelled by end() and can
    // still fire afterwards — emitting 'error' with no listener attached
    // makes EventEmitter throw instead of just no-op'ing. Keeping the
    // (isCurrent()-guarded) listeners in place lets that stale event get
    // swallowed harmlessly instead.
    this.client?.end(true);

    const client = mqtt.connect(url, {
      username: cfg.mqttUser || undefined,
      password: cfg.mqttPass || undefined,
      clientId: `pwa_${crypto.randomUUID().slice(0, 8)}`,
      clean: true,
      reconnectPeriod: 0,
      connectTimeout: 8000,
    });
    this.client = client;
    const isCurrent = () => this.client === client;

    client.on('connect', () => {
      if (!isCurrent()) return;
      this.backoffMs = INITIAL_BACKOFF_MS;
      this.setState('connected');
      client.subscribe(WILDCARD_TOPICS, { qos: 1 }, (err) => {
        if (err) console.error('[mqtt] subscribe failed', WILDCARD_TOPICS, err);
      });
    });
    client.on('message', (topic, payload) => {
      if (!isCurrent()) return;
      this.handleIncoming(topic, payload);
    });
    client.on('close', () => {
      if (!isCurrent()) return;
      this.scheduleReconnect();
    });
    client.on('error', (err) => {
      if (!isCurrent()) return;
      console.warn('[mqtt] connection error', err);
      this.setState('error');
    });
  }

  private handleIncoming(topic: string, payload: Uint8Array): void {
    const parsed = parseDeviceTopic(topic);
    if (!parsed) return;
    const { deviceId, kind } = parsed;

    if (deviceId !== this.currentDeviceId) {
      // Only a device actually reporting itself online can become "current"
      // — never switch onto a stale retained message from a board that's
      // since been repurposed. Announce/telemetry/alerts from an unknown
      // device are ignored until its own status confirms it's live.
      if (kind !== 'status' || parseDeviceStatus(payload) !== 'online') return;
      this.currentDeviceId = deviceId;
      this.deviceListeners.forEach((fn) => fn(deviceId));
    }
    // A "current device went offline" status still passes through here —
    // deliberately not cleared, so the UI keeps showing its last-known
    // state via the existing stale-data handling instead of blanking out.

    this.messageHandler?.(kind, payload);
  }

  private scheduleReconnect(): void {
    if (this.userDisconnected || !this.lastConfig) return;
    this.setState('reconnecting');
    this.reconnectTimer = setTimeout(() => {
      if (this.lastConfig) this.openConnection(this.lastConfig);
    }, this.backoffMs);
    this.backoffMs = Math.min(this.backoffMs * 2, MAX_BACKOFF_MS);
  }

  private setState(next: ConnState): void {
    this.state = next;
    this.stateListeners.forEach((fn) => fn(next));
  }
}
