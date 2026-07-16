import { StatCard } from '../../../components/StatCard';
import { formatDuration } from '../../../lib/format';
import styles from './DryProgressCard.module.css';

interface DryProgressCardProps {
  dryProgressPct: number;
  moistureDeltaGm3: number | null;
  dryDoneThresholdGm3: number;
  elapsedSec: number;
  estimatedRemainingSec: number;
}

export function DryProgressCard({
  dryProgressPct,
  moistureDeltaGm3,
  dryDoneThresholdGm3,
  elapsedSec,
  estimatedRemainingSec,
}: DryProgressCardProps) {
  return (
    <StatCard title="Drying Progress">
      <div className={styles.progressTrack}>
        <div className={styles.progressFill} style={{ width: `${Math.min(100, Math.max(0, dryProgressPct))}%` }} />
      </div>
      <div className={styles.row}>
        <span className={`${styles.value} tabular-nums`}>{dryProgressPct}%</span>
        <span className={styles.sub}>
          ΔAH {moistureDeltaGm3 !== null ? moistureDeltaGm3.toFixed(2) : '—'} / {dryDoneThresholdGm3.toFixed(2)} g/m³
        </span>
      </div>
      <div className={styles.timers}>
        <span>Elapsed {formatDuration(elapsedSec)}</span>
        <span>Remaining ~{formatDuration(estimatedRemainingSec)}</span>
      </div>
    </StatCard>
  );
}
