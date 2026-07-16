import { StatCard } from '../../../components/StatCard';
import { formatPct, formatTemp } from '../../../lib/format';
import styles from './TempHumidityCard.module.css';

interface TempHumidityCardProps {
  tempInlet: number | null | undefined;
  humidityInlet: number | null | undefined;
  tempChamber: number | null | undefined;
  humidityChamber: number | null | undefined;
}

export function TempHumidityCard({
  tempInlet,
  humidityInlet,
  tempChamber,
  humidityChamber,
}: TempHumidityCardProps) {
  return (
    <StatCard title="Temperature & Humidity">
      <div className={styles.row}>
        <div className={styles.col}>
          <span className={styles.label}>Inlet</span>
          <span className={`${styles.value} tabular-nums`}>{formatTemp(tempInlet)}</span>
          <span className={styles.sub}>{formatPct(humidityInlet)} RH</span>
        </div>
        <div className={styles.col}>
          <span className={styles.label}>Chamber</span>
          <span className={`${styles.value} tabular-nums`}>{formatTemp(tempChamber)}</span>
          <span className={styles.sub}>{formatPct(humidityChamber)} RH</span>
        </div>
      </div>
    </StatCard>
  );
}
