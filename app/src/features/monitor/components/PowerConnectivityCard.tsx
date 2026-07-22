import { Badge } from '../../../components/Badge';
import { BoltIcon } from '../../../components/icons/BoltIcon';
import styles from './PowerConnectivityCard.module.css';

interface PowerConnectivityCardProps {
  batteryVoltage: number | undefined;
  batteryPct: number | undefined;
  batteryCharging: boolean | undefined;
  wifiRssi: number;
}

function rssiBars(rssi: number): number {
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  return 1;
}

// Rough band matching the firmware's voltage-based warning/critical
// thresholds (Config.h BATTERY_LOW_VOLTAGE_V / BATTERY_CRITICAL_VOLTAGE_V)
// translated to the SoC curve — the device is the source of truth for the
// actual alarm, this just colors the strip to match.
function batteryFillTone(pct: number | undefined): '' | 'warning' | 'critical' {
  if (pct === undefined) return '';
  if (pct <= 10) return 'critical';
  if (pct <= 20) return 'warning';
  return '';
}

/**
 * Slim system-status strip — battery level/charging and Wi-Fi signal.
 * Lives at the top of the Monitor screen, in its own card, so it's the
 * first thing visible with no scrolling. This is glanceable status, not
 * a detail view, so it stays a single compact row rather than a full card.
 */
export function PowerConnectivityCard({
  batteryVoltage,
  batteryPct,
  batteryCharging,
  wifiRssi,
}: PowerConnectivityCardProps) {
  const bars = rssiBars(wifiRssi);
  const tone = batteryFillTone(batteryPct);

  return (
    <div className={styles.strip}>
      <div className={styles.group}>
        <span className={`${styles.pct} tabular-nums`}>
          {batteryPct !== undefined ? `${batteryPct}%` : 'n/a'}
        </span>
        <div className={styles.battTrack}>
          <div
            className={`${styles.battFill} ${tone ? styles[tone] : ''}`}
            style={{ width: `${Math.min(100, Math.max(0, batteryPct ?? 0))}%` }}
          />
        </div>
        {batteryVoltage !== undefined && (
          <span className={`${styles.battVoltage} tabular-nums`}>{batteryVoltage.toFixed(1)}V</span>
        )}
        {batteryCharging && (
          <Badge tone="good">
            <span className={styles.chargingBadge}>
              <BoltIcon /> Charging
            </span>
          </Badge>
        )}
      </div>

      <div className={styles.group}>
        <span className={styles.wifi}>
          {[1, 2, 3, 4].map((i) => (
            <span key={i} className={`${styles.bar} ${i <= bars ? styles.barFilled : ''}`} />
          ))}
        </span>
        <span className={`${styles.rssiValue} tabular-nums`}>{wifiRssi} dBm</span>
      </div>
    </div>
  );
}
