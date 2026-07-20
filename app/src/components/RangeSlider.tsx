import { useEffect, useState, type CSSProperties } from 'react';
import styles from './RangeSlider.module.css';

interface RangeSliderProps {
  label: string;
  min: number;
  max: number;
  step?: number;
  value: number;
  unit?: string;
  disabled?: boolean;
  onCommit: (value: number) => void;
}

export function RangeSlider({
  label,
  min,
  max,
  step = 1,
  value,
  unit = '',
  disabled,
  onCommit,
}: RangeSliderProps) {
  const [local, setLocal] = useState(value);

  useEffect(() => setLocal(value), [value]);

  const pct = ((local - min) / (max - min)) * 100;

  return (
    <div className={styles.wrap}>
      <div className={styles.header}>
        <span className={styles.label}>{label}</span>
        <span className={`${styles.value} tabular-nums`}>
          {local}
          {unit}
        </span>
      </div>
      <input
        type="range"
        min={min}
        max={max}
        step={step}
        value={local}
        disabled={disabled}
        onChange={(e) => setLocal(Number(e.target.value))}
        onMouseUp={() => onCommit(local)}
        onTouchEnd={() => onCommit(local)}
        onKeyUp={() => onCommit(local)}
        className={styles.slider}
        style={{ '--pct': `${pct}%` } as CSSProperties}
        aria-label={label}
      />
      <div className={styles.bounds}>
        <span>
          {min}
          {unit}
        </span>
        <span>
          {max}
          {unit}
        </span>
      </div>
    </div>
  );
}
