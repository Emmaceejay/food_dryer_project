import { useState, type FormEvent } from 'react';
import type { CustomProfilePayload } from '../../../types/wire';
import type { CommandPublisher } from '../../../mqtt/commands';
import { Button } from '../../../components/Button';
import styles from './ProfileEditor.module.css';

const SLOTS = ['custom_0', 'custom_1', 'custom_2', 'custom_3', 'custom_4'];
const GLOBAL_MAX_TEMP = 80;

interface ProfileEditorProps {
  commands: CommandPublisher | undefined;
  authToken: string | undefined;
}

interface FormState {
  slot: string;
  label: string;
  targetTemp: string;
  foodCategory: '' | 'meat' | 'fish';
  fan1SpeedPct: string;
  durationMin: string;
  durationMax: string;
  dryDoneThreshold: string;
}

const EMPTY: FormState = {
  slot: SLOTS[0],
  label: '',
  targetTemp: '',
  foodCategory: '',
  fan1SpeedPct: '70',
  durationMin: '4',
  durationMax: '12',
  dryDoneThreshold: '1.5',
};

export function ProfileEditor({ commands, authToken }: ProfileEditorProps) {
  const [form, setForm] = useState<FormState>(EMPTY);
  const [error, setError] = useState<string | undefined>(undefined);
  const [sent, setSent] = useState(false);

  function update<K extends keyof FormState>(key: K, value: FormState[K]) {
    setForm((f) => ({ ...f, [key]: value }));
    setSent(false);
  }

  function validate(): CustomProfilePayload | null {
    const targetTemp = Number(form.targetTemp);
    if (!form.label.trim()) {
      setError('Label is required.');
      return null;
    }
    if (!Number.isFinite(targetTemp) || targetTemp <= 0) {
      setError('Target temperature must be a positive number.');
      return null;
    }
    if (targetTemp > GLOBAL_MAX_TEMP) {
      setError(`Target temperature exceeds the ${GLOBAL_MAX_TEMP}°C firmware ceiling.`);
      return null;
    }
    const floor = form.foodCategory === 'meat' || form.foodCategory === 'fish' ? 60 : 35;
    if (targetTemp < floor) {
      setError(`Target temperature is below the ${floor}°C floor for this food category.`);
      return null;
    }
    const fanPct = Number(form.fan1SpeedPct);
    if (!Number.isFinite(fanPct) || fanPct < 0 || fanPct > 100) {
      setError('Fan speed must be between 0 and 100%.');
      return null;
    }

    setError(undefined);
    return {
      id: form.slot,
      label: form.label.trim(),
      target_temp: targetTemp,
      food_category: form.foodCategory || undefined,
      fan1_speed_pct: fanPct,
      duration_hours_min: Number(form.durationMin) || undefined,
      duration_hours_max: Number(form.durationMax) || undefined,
      dry_done_threshold_gm3: Number(form.dryDoneThreshold) || undefined,
    };
  }

  function handleSubmit(e: FormEvent) {
    e.preventDefault();
    if (!authToken) {
      setError('An auth token is required to push a custom profile — set it above first.');
      return;
    }
    const profile = validate();
    if (!profile || !commands) return;
    commands.pushCustomProfile(authToken, profile);
    setSent(true);
  }

  return (
    <form className={styles.form} onSubmit={handleSubmit}>
      <div className={styles.row}>
        <label className={styles.field}>
          Slot
          <select value={form.slot} onChange={(e) => update('slot', e.target.value)}>
            {SLOTS.map((s) => (
              <option key={s} value={s}>
                {s}
              </option>
            ))}
          </select>
        </label>
        <label className={styles.field}>
          Label
          <input value={form.label} onChange={(e) => update('label', e.target.value)} placeholder="e.g. Mango" />
        </label>
      </div>

      <div className={styles.row}>
        <label className={styles.field}>
          Target temp (°C)
          <input
            type="number"
            step="0.5"
            value={form.targetTemp}
            onChange={(e) => update('targetTemp', e.target.value)}
          />
        </label>
        <label className={styles.field}>
          Food category
          <select value={form.foodCategory} onChange={(e) => update('foodCategory', e.target.value as FormState['foodCategory'])}>
            <option value="">None (35°C floor)</option>
            <option value="meat">Meat (60°C floor)</option>
            <option value="fish">Fish (60°C floor)</option>
          </select>
        </label>
      </div>

      <div className={styles.row}>
        <label className={styles.field}>
          Exhaust fan speed (%)
          <input
            type="number"
            min={0}
            max={100}
            value={form.fan1SpeedPct}
            onChange={(e) => update('fan1SpeedPct', e.target.value)}
          />
        </label>
        <label className={styles.field}>
          Dry-done ΔAH threshold (g/m³)
          <input
            type="number"
            step="0.1"
            value={form.dryDoneThreshold}
            onChange={(e) => update('dryDoneThreshold', e.target.value)}
          />
        </label>
      </div>

      <div className={styles.row}>
        <label className={styles.field}>
          Duration min (hours)
          <input type="number" value={form.durationMin} onChange={(e) => update('durationMin', e.target.value)} />
        </label>
        <label className={styles.field}>
          Duration max (hours)
          <input type="number" value={form.durationMax} onChange={(e) => update('durationMax', e.target.value)} />
        </label>
      </div>

      {error && <p className={styles.error}>{error}</p>}
      {sent && !error && <p className={styles.ok}>Custom profile sent to device.</p>}

      <Button type="submit" variant="primary" disabled={!commands}>
        Push custom profile
      </Button>
    </form>
  );
}
