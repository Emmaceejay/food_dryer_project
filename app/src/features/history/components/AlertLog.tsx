import type { AlertRow } from '../../../db/schema';
import { Badge } from '../../../components/Badge';
import { formatAlertName, formatDateTime } from '../../../lib/format';
import styles from './AlertLog.module.css';

export function AlertLog({ alerts }: { alerts: AlertRow[] }) {
  if (alerts.length === 0) {
    return <p className={styles.empty}>No alerts in this window.</p>;
  }

  return (
    <ul className={styles.list}>
      {alerts.map((alert) => (
        <li key={alert.id} className={styles.row}>
          <Badge tone={alert.state === 'raised' ? 'critical' : 'good'}>
            {alert.state === 'raised' ? 'Raised' : 'Cleared'}
          </Badge>
          <span className={styles.name}>{formatAlertName(alert.alert)}</span>
          <span className={styles.time}>{formatDateTime(alert.ts)}</span>
        </li>
      ))}
    </ul>
  );
}
