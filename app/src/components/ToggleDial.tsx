import styles from './ToggleDial.module.css';

interface ToggleDialProps {
  label: string;
  on: boolean;
  disabled?: boolean;
  onToggle: () => void;
  size?: number;
}

export function ToggleDial({ label, on, disabled, onToggle, size = 76 }: ToggleDialProps) {
  return (
    <div className={styles.wrap}>
      <button
        type="button"
        className={`${styles.dial} ${on ? styles.on : ''}`}
        style={{ width: size, height: size }}
        disabled={disabled}
        onClick={onToggle}
        aria-pressed={on}
      >
        {on ? 'ON' : 'OFF'}
      </button>
      <span className={styles.label}>{label}</span>
    </div>
  );
}
