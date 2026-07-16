import { StatCard } from '../../../components/StatCard';
import styles from './PowerConnectivityCard.module.css';

interface PowerConnectivityCardProps {
  batteryVoltage: number | undefined;
  wifiRssi: number;
}

function rssiBars(rssi: number): number {
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  return 1;
}

export function PowerConnectivityCard({ batteryVoltage, wifiRssi }: PowerConnectivityCardProps) {
  const bars = rssiBars(wifiRssi);

  return (
    <StatCard title="Power & Wi-Fi">
      <div className={styles.row}>
        <div className={styles.col}>
          <span className={styles.label}>Battery</span>
          <span className={`${styles.value} tabular-nums`}>
            {batteryVoltage !== undefined ? `${batteryVoltage.toFixed(1)}V` : 'n/a'}
          </span>
        </div>
        <div className={styles.col}>
          <span className={styles.label}>Wi-Fi signal</span>
          <span className={styles.wifi}>
            {[1, 2, 3, 4].map((i) => (
              <span key={i} className={`${styles.bar} ${i <= bars ? styles.barFilled : ''}`} />
            ))}
            <span className={`${styles.rssiValue} tabular-nums`}>{wifiRssi} dBm</span>
          </span>
        </div>
      </div>
    </StatCard>
  );
}
