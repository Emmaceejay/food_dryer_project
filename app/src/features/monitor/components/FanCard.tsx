import { StatCard } from '../../../components/StatCard';
import { FanIcon } from '../../../components/icons/FanIcon';
import styles from './FanCard.module.css';

interface FanCardProps {
  // Relay-switched hardware — on or off, no speed regulation, no RPM
  // feedback (no PWM/tach wiring in this build), so this is a boolean
  // rather than a percentage (see design doc / build guide).
  running: boolean;
}

export function FanCard({ running }: FanCardProps) {
  return (
    <StatCard title="Exhaust Fan">
      <div className={styles.row}>
        <FanIcon spinning={running} className={running ? styles.iconOn : styles.icon} />
        <div className={styles.col}>
          <span className={`${styles.value} tabular-nums`}>{running ? 'ON' : 'OFF'}</span>
        </div>
      </div>
    </StatCard>
  );
}
