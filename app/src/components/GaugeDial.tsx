import styles from './GaugeDial.module.css';

interface GaugeDialProps {
  label: string;
  value: number | null | undefined;
  min: number;
  max: number;
  unit?: string;
  decimals?: number;
  size?: number;
}

const STROKE_WIDTH = 10;

export function GaugeDial({ label, value, min, max, unit = '', decimals = 1, size = 148 }: GaugeDialProps) {
  const radius = (size - STROKE_WIDTH) / 2;
  const circumference = 2 * Math.PI * radius;
  const hasValue = value !== null && value !== undefined && Number.isFinite(value);
  const clamped = hasValue ? Math.min(max, Math.max(min, value)) : min;
  const pct = (clamped - min) / (max - min);
  const dashOffset = circumference * (1 - pct);

  return (
    <div className={styles.wrap}>
      <div className={styles.dial} style={{ width: size, height: size }}>
        <svg width={size} height={size} viewBox={`0 0 ${size} ${size}`}>
          <circle cx={size / 2} cy={size / 2} r={radius} className={styles.track} strokeWidth={STROKE_WIDTH} fill="none" />
          {hasValue && (
            <circle
              cx={size / 2}
              cy={size / 2}
              r={radius}
              className={styles.fill}
              strokeWidth={STROKE_WIDTH}
              fill="none"
              strokeDasharray={circumference}
              strokeDashoffset={dashOffset}
              strokeLinecap="round"
              transform={`rotate(-90 ${size / 2} ${size / 2})`}
            />
          )}
        </svg>
        <div className={styles.center}>
          <span className={`${styles.value} tabular-nums`}>
            {hasValue ? value.toFixed(decimals) : '—'}
            {unit && <span className={styles.unit}>{unit}</span>}
          </span>
          <span className={styles.label}>{label}</span>
        </div>
      </div>
      <div className={styles.scale} style={{ width: size }}>
        <span className="tabular-nums">{min}</span>
        <span className="tabular-nums">{max}</span>
      </div>
    </div>
  );
}
