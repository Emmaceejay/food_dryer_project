import { StatCard } from '../../../components/StatCard';
import { Badge } from '../../../components/Badge';
import { FanIcon } from '../../../components/icons/FanIcon';
import type { HeatPhase } from '../../../types/wire';
import { formatPct } from '../../../lib/format';
import styles from './HeaterCard.module.css';

interface HeaterCardProps {
  heater1On: boolean;
  heater1DutyPct: number;
  heater2On: boolean;
  heater2DutyPct: number;
  heatPhase: HeatPhase | undefined;
}

export function HeaterCard({ heater1On, heater1DutyPct, heater2On, heater2DutyPct, heatPhase }: HeaterCardProps) {
  return (
    <StatCard
      title="Heater + Fan Units"
      footer={
        heatPhase && (
          <Badge tone={heatPhase === 'boost' ? 'accent' : 'good'}>
            {heatPhase === 'boost' ? 'Boost' : 'Maintain'}
          </Badge>
        )
      }
    >
      <div className={styles.row}>
        <div className={`${styles.unit} ${heater1On ? styles.unitOn : ''}`}>
          <FanIcon spinning={heater1On} className={styles.icon} />
          <span className={styles.label}>Power-saver</span>
          <span className={`${styles.state} tabular-nums`}>{heater1On ? 'ON' : 'OFF'}</span>
          <span className={styles.sub}>{formatPct(heater1DutyPct)} duty</span>
        </div>
        <div className={`${styles.unit} ${heater2On ? styles.unitOn : ''}`}>
          <FanIcon spinning={heater2On} className={styles.icon} />
          <span className={styles.label}>Boost</span>
          <span className={`${styles.state} tabular-nums`}>{heater2On ? 'ON' : 'OFF'}</span>
          <span className={styles.sub}>{formatPct(heater2DutyPct)} duty</span>
        </div>
      </div>
    </StatCard>
  );
}
