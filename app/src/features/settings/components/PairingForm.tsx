import { useState } from 'react';
import type { ConnectionConfig } from '../../../types/domain';
import type { AnnouncePayload } from '../../../types/wire';
import { DryerMqttClient } from '../../../mqtt/client';
import { decodeJson, parseAnnounce } from '../../../mqtt/codec';
import { deviceIdFromTopic } from '../../../mqtt/topics';
import { Button } from '../../../components/Button';
import styles from './PairingForm.module.css';

const DISCOVERY_WINDOW_MS = 5000;

const DEFAULTS: ConnectionConfig = {
  mqttHost: 'broker.hivemq.com',
  mqttPort: 8884,
  mqttUseTls: true,
  mqttPath: '/mqtt',
  deviceId: '',
};

interface PairingFormProps {
  initial: ConnectionConfig | undefined;
  onSave: (cfg: ConnectionConfig) => void;
}

export function PairingForm({ initial, onSave }: PairingFormProps) {
  const [form, setForm] = useState<ConnectionConfig>(initial ?? DEFAULTS);
  const [showToken, setShowToken] = useState(false);
  const [discovering, setDiscovering] = useState(false);
  const [discovered, setDiscovered] = useState<AnnouncePayload[]>([]);
  const [testResult, setTestResult] = useState<'idle' | 'testing' | 'ok' | 'fail'>('idle');

  function update<K extends keyof ConnectionConfig>(key: K, value: ConnectionConfig[K]) {
    setForm((f) => ({ ...f, [key]: value }));
  }

  function runDiscovery() {
    setDiscovering(true);
    setDiscovered([]);
    const client = new DryerMqttClient();
    const found = new Map<string, AnnouncePayload>();

    client.onMessage((topic, payload) => {
      if (!topic.endsWith('/announce')) return;
      const parsed = parseAnnounce(decodeJson(payload));
      const id = deviceIdFromTopic(topic);
      if (parsed && id) found.set(id, parsed);
    });

    client.connect({ ...form, deviceId: '__discovery__' });
    // subscribeDevice() targets a specific device; for discovery we want the wildcard.
    const unsubscribeState = client.onState((state) => {
      if (state === 'connected') client.subscribeDiscovery();
    });

    setTimeout(() => {
      unsubscribeState();
      client.disconnect();
      setDiscovered(Array.from(found.values()));
      setDiscovering(false);
    }, DISCOVERY_WINDOW_MS);
  }

  function testConnection() {
    setTestResult('testing');
    const client = new DryerMqttClient();
    client.connect(form);
    const unsubscribe = client.onState((state) => {
      if (state === 'connected') {
        setTestResult('ok');
        unsubscribe();
        client.disconnect();
      } else if (state === 'error') {
        setTestResult('fail');
        unsubscribe();
        client.disconnect();
      }
    });
    setTimeout(() => {
      unsubscribe();
      client.disconnect();
      setTestResult((r) => (r === 'testing' ? 'fail' : r));
    }, 8000);
  }

  return (
    <form
      className={styles.form}
      onSubmit={(e) => {
        e.preventDefault();
        onSave(form);
      }}
    >
      <div className={styles.row}>
        <label className={styles.field}>
          Broker host
          <input
            value={form.mqttHost}
            onChange={(e) => update('mqttHost', e.target.value)}
            required
          />
        </label>
        <label className={styles.field}>
          Port
          <input
            type="number"
            value={form.mqttPort}
            onChange={(e) => update('mqttPort', Number(e.target.value))}
            required
          />
        </label>
      </div>

      <div className={styles.row}>
        <label className={styles.checkbox}>
          <input
            type="checkbox"
            checked={form.mqttUseTls}
            onChange={(e) => update('mqttUseTls', e.target.checked)}
          />
          Use TLS (wss://)
        </label>
        <label className={styles.field}>
          WebSocket path
          <input value={form.mqttPath} onChange={(e) => update('mqttPath', e.target.value)} />
        </label>
      </div>

      <div className={styles.row}>
        <label className={styles.field}>
          Broker username <span className={styles.optional}>(optional)</span>
          <input value={form.mqttUser ?? ''} onChange={(e) => update('mqttUser', e.target.value)} />
        </label>
        <label className={styles.field}>
          Broker password <span className={styles.optional}>(optional)</span>
          <input
            type="password"
            value={form.mqttPass ?? ''}
            onChange={(e) => update('mqttPass', e.target.value)}
          />
        </label>
      </div>

      <div className={styles.discoveryRow}>
        <label className={styles.field}>
          Device ID
          <input
            value={form.deviceId}
            onChange={(e) => update('deviceId', e.target.value)}
            placeholder="e.g. A1B2C3D4E5F6"
            required
          />
        </label>
        <Button type="button" onClick={runDiscovery} disabled={discovering}>
          {discovering ? 'Listening…' : 'Discover device'}
        </Button>
      </div>

      {discovered.length > 0 && (
        <ul className={styles.discoveryList}>
          {discovered.map((d) => (
            <li key={d.device_id}>
              <button type="button" onClick={() => update('deviceId', d.device_id)}>
                {d.name} · {d.device_id} · fw {d.firmware}
              </button>
            </li>
          ))}
        </ul>
      )}

      <label className={styles.field}>
        Auth token <span className={styles.optional}>(from serial log / captive portal at first boot — required for broker reconfig and custom-profile push)</span>
        <div className={styles.tokenRow}>
          <input
            type={showToken ? 'text' : 'password'}
            value={form.authToken ?? ''}
            onChange={(e) => update('authToken', e.target.value)}
          />
          <button type="button" className={styles.revealBtn} onClick={() => setShowToken((s) => !s)}>
            {showToken ? 'Hide' : 'Show'}
          </button>
        </div>
      </label>

      <div className={styles.actions}>
        <Button type="button" onClick={testConnection} disabled={testResult === 'testing'}>
          {testResult === 'testing' ? 'Testing…' : 'Test connection'}
        </Button>
        {testResult === 'ok' && <span className={styles.ok}>Connected successfully</span>}
        {testResult === 'fail' && <span className={styles.fail}>Could not connect — check host/port/TLS</span>}
        <Button type="submit" variant="primary">
          Save pairing
        </Button>
      </div>
    </form>
  );
}
