import type { HeaterMode } from '../../../types/wire';
import styles from './HeaterModeSelector.module.css';

const OPTIONS: { id: HeaterMode; label: string }[] = [
  { id: 'auto', label: 'Auto' },
  { id: 'boost', label: 'Fast Heat' },
  { id: 'power_saver', label: 'Power Save' },
];

interface HeaterModeSelectorProps {
  mode: HeaterMode | undefined;
  disabled: boolean;
  onSelect: (mode: HeaterMode) => void;
}

/**
 * Which heater channel(s) run when heat is called for — both heater+fan
 * units are locked together as a pair, so this replaces separate per-unit
 * buttons: Auto (temperature-driven), Fast Heat (both units, quicker but
 * more power), Power Save (one unit only, slower but power-conservative).
 * Driven by the device's own reported `heater_mode`, not optimistic local
 * state, so it always reflects what the firmware is actually doing.
 */
export function HeaterModeSelector({ mode, disabled, onSelect }: HeaterModeSelectorProps) {
  return (
    <div className={styles.wrap}>
      <span className={styles.label}>Heater Mode</span>
      <div className={styles.segmented} role="group" aria-label="Heater mode">
        {OPTIONS.map((opt) => (
          <button
            key={opt.id}
            type="button"
            className={`${styles.segment} ${mode === opt.id ? styles.active : ''}`}
            disabled={disabled}
            onClick={() => onSelect(opt.id)}
          >
            {opt.label}
          </button>
        ))}
      </div>
    </div>
  );
}
