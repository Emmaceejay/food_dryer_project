import { StatCard } from '../../../components/StatCard';
import { formatPct, formatTemp } from '../../../lib/format';
import styles from './TempHumidityCard.module.css';

interface TempHumidityCardProps {
  tempInlet: number | null | undefined;
  humidityInlet: number | null | undefined;
}

export function TempHumidityCard({ tempInlet, humidityInlet }: TempHumidityCardProps) {
  return (
    <StatCard title="Inlet Air">
      <span className={`${styles.value} tabular-nums`}>{formatTemp(tempInlet)}</span>
      <span className={styles.sub}>{formatPct(humidityInlet)} moisture</span>
    </StatCard>
  );
}
