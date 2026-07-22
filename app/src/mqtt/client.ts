import mqtt, { type MqttClient } from 'mqtt';
import type { BrokerConfig } from '../config/env';
import { deviceTopics } from './topics';

export type ConnState = 'idle' | 'connecting' | 'connected' | 'reconnecting' | 'error';

/** The fixed build-time broker config plus which device to talk to. */
export interface MqttConnectTarget extends BrokerConfig {
  deviceId: string;
}

type MessageHandler = (topic: string, payload: Uint8Array) => void;
type StateHandler = (state: ConnState) => void;

const INITIAL_BACKOFF_MS = 1000;
const MAX_BACKOFF_MS = 30_000;

/**
 * Thin wrapper around mqtt.js with a controllable exponential backoff
 * (mqtt.js's built-in `reconnectPeriod` is a fixed interval, not exponential),
 * so the UI can reflect a meaningful connection state.
 */
export class DryerMqttClient {
  private client?: MqttClient;
  private backoffMs = INITIAL_BACKOFF_MS;
  private reconnectTimer?: ReturnType<typeof setTimeout>;
  private state: ConnState = 'idle';
  private stateListeners = new Set<StateHandler>();
  private messageHandler?: MessageHandler;
  private lastConfig?: MqttConnectTarget;
  private userDisconnected = false;

  getState(): ConnState {
    return this.state;
  }

  onState(fn: StateHandler): () => void {
    this.stateListeners.add(fn);
    return () => this.stateListeners.delete(fn);
  }

  onMessage(fn: MessageHandler): void {
    this.messageHandler = fn;
  }

  connect(cfg: MqttConnectTarget): void {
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

  /** Subscribes to the standard device topics for the given device id. */
  subscribeDevice(deviceId: string): void {
    const topics = deviceTopics(deviceId);
    const list = [topics.status, topics.announce, topics.telemetry, topics.alerts];
    this.client?.subscribe(list, { qos: 1 }, (err) => {
      if (err) console.error('[mqtt] subscribe failed', list, err);
    });
  }

  /** Briefly subscribes to wildcard announce/status topics for device discovery. */
  subscribeDiscovery(): void {
    this.client?.subscribe(['devices/+/announce', 'devices/+/status'], { qos: 1 });
  }

  unsubscribeDiscovery(): void {
    this.client?.unsubscribe(['devices/+/announce', 'devices/+/status']);
  }

  publish(topic: string, payload: object): void {
    this.client?.publish(topic, JSON.stringify(payload), { qos: 1 });
  }

  private openConnection(cfg: MqttConnectTarget): void {
    const proto = cfg.mqttUseTls ? 'wss' : 'ws';
    const path = cfg.mqttPath || '/mqtt';
    const url = `${proto}://${cfg.mqttHost}:${cfg.mqttPort}${path}`;
    this.setState('connecting');

    this.client?.removeAllListeners();
    this.client = mqtt.connect(url, {
      username: cfg.mqttUser || undefined,
      password: cfg.mqttPass || undefined,
      clientId: `pwa_${crypto.randomUUID().slice(0, 8)}`,
      clean: true,
      reconnectPeriod: 0,
      connectTimeout: 8000,
    });

    this.client.on('connect', () => {
      this.backoffMs = INITIAL_BACKOFF_MS;
      this.setState('connected');
      this.subscribeDevice(cfg.deviceId);
    });
    this.client.on('message', (topic, payload) => this.messageHandler?.(topic, payload));
    this.client.on('close', () => this.scheduleReconnect());
    this.client.on('error', (err) => {
      console.warn('[mqtt] connection error', err);
      this.setState('error');
    });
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
