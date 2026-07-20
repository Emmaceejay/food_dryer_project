import type { AlertName } from '../types/wire';
import { formatAlertName } from '../lib/format';
import { Button } from './Button';
import { AlertIcon } from './icons/AlertIcon';
import styles from './AlertBanner.module.css';

interface AlertBannerProps {
  alerts: AlertName[];
  onAcknowledge: () => void;
  disabled?: boolean;
}

export function AlertBanner({ alerts, onAcknowledge, disabled }: AlertBannerProps) {
  if (alerts.length === 0) return null;

  return (
    <div className={styles.banner} role="alert">
      <div className={styles.list}>
        {alerts.map((alert) => (
          <span key={alert} className={styles.item}>
            <AlertIcon className={styles.icon} /> {formatAlertName(alert)}
          </span>
        ))}
      </div>
      <Button variant="danger" onClick={onAcknowledge} disabled={disabled}>
        Acknowledge
      </Button>
    </div>
  );
}
