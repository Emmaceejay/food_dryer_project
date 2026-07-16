import { useState } from 'react';
import type { CommandPublisher } from '../../../mqtt/commands';
import { formatProfileLabel } from '../../../lib/format';
import styles from './ProfileSelector.module.css';

const BUILTIN_PROFILES = ['fruit', 'vegetable', 'meat', 'fish'];

interface ProfileSelectorProps {
  activeProfile: string | undefined;
  targetTemp: number | undefined;
  commands: CommandPublisher | undefined;
  disabled: boolean;
}

export function ProfileSelector({ activeProfile, targetTemp, commands, disabled }: ProfileSelectorProps) {
  const [tempInput, setTempInput] = useState('');

  return (
    <div className={styles.wrap}>
      <div className={styles.segmented} role="group" aria-label="Drying profile">
        {BUILTIN_PROFILES.map((id) => (
          <button
            key={id}
            type="button"
            className={`${styles.segment} ${activeProfile === id ? styles.active : ''}`}
            disabled={disabled}
            onClick={() => commands?.setProfile(id)}
          >
            {formatProfileLabel(id)}
          </button>
        ))}
      </div>

      <form
        className={styles.tempOverride}
        onSubmit={(e) => {
          e.preventDefault();
          const value = Number(tempInput);
          if (Number.isFinite(value) && value > 0) commands?.setTargetTemp(value);
          setTempInput('');
        }}
      >
        <label className={styles.label}>
          Target temp
          <input
            type="number"
            inputMode="decimal"
            step="0.5"
            placeholder={targetTemp !== undefined ? targetTemp.toFixed(1) : '—'}
            value={tempInput}
            disabled={disabled}
            onChange={(e) => setTempInput(e.target.value)}
            className={styles.input}
          />
          <span>°C</span>
        </label>
        <button type="submit" className={styles.applyBtn} disabled={disabled || tempInput === ''}>
          Set
        </button>
      </form>
    </div>
  );
}
