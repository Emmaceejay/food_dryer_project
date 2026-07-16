import type { AnnouncePayload } from '../../../types/wire';
import { Badge } from '../../../components/Badge';
import styles from './DeviceInfoCard.module.css';

export function DeviceInfoCard({ announce }: { announce: AnnouncePayload | undefined }) {
  if (!announce) {
    return <p className={styles.empty}>No device information yet — pair and connect first.</p>;
  }

  return (
    <div className={styles.card}>
      <dl className={styles.grid}>
        <dt>Name</dt>
        <dd>{announce.name}</dd>
        <dt>Device ID</dt>
        <dd className="tabular-nums">{announce.device_id}</dd>
        <dt>Firmware</dt>
        <dd>{announce.firmware}</dd>
        <dt>Local IP</dt>
        <dd className="tabular-nums">{announce.local_ip}</dd>
        <dt>Fan wiring</dt>
        <dd>{announce.fan_wiring}</dd>
      </dl>
      <div className={styles.caps}>
        {announce.capabilities.map((cap) => (
          <Badge key={cap} tone="neutral">
            {cap}
          </Badge>
        ))}
      </div>
    </div>
  );
}
