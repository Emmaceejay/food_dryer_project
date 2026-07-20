import { StatCard } from '../../../components/StatCard';
import { FanIcon } from '../../../components/icons/FanIcon';
import { formatRpm } from '../../../lib/format';
import styles from './FanCard.module.css';

interface FanCardProps {
  // Relay-switched hardware — on or off, no speed regulation, so this is
  // a boolean rather than a percentage (see design doc / build guide).
  running: boolean;
  rpm: number;
}

export function FanCard({ running, rpm }: FanCardProps) {
  return (
    <StatCard title="Exhaust Fan">
      <div className={styles.row}>
        <FanIcon spinning={running} className={running ? styles.iconOn : styles.icon} />
        <div className={styles.col}>
          <span className={`${styles.value} tabular-nums`}>{running ? 'ON' : 'OFF'}</span>
          <span className={styles.sub}>{formatRpm(rpm)}</span>
        </div>
      </div>
    </StatCard>
  );
}
