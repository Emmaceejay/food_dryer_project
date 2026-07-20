import type { ReactNode } from 'react';
import { NavBar, type ScreenId } from './NavBar';
import { ConnectionStatusPill } from '../ConnectionStatusPill';
import { Badge } from '../Badge';
import { ThermometerIcon } from '../icons/ThermometerIcon';
import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import styles from './AppShell.module.css';

interface AppShellProps {
  active: ScreenId;
  onSelect: (screen: ScreenId) => void;
  children: ReactNode;
}

export function AppShell({ active, onSelect, children }: AppShellProps) {
  const { connState } = useConnection();
  const { announce, deviceOnline } = useDevice();

  return (
    <div className={styles.shell}>
      <header className={styles.header}>
        <div className={styles.identity}>
          <span className={styles.appName}>
            <ThermometerIcon className={styles.appIcon} /> Food Dryer
          </span>
          {announce && <span className={styles.deviceName}>{announce.name}</span>}
        </div>
        <div className={styles.statusGroup}>
          {deviceOnline !== undefined && (
            <Badge tone={deviceOnline ? 'good' : 'neutral'}>
              {deviceOnline ? 'Device online' : 'Device offline'}
            </Badge>
          )}
          <ConnectionStatusPill state={connState} />
        </div>
      </header>

      <div className={styles.navRow}>
        <NavBar active={active} onSelect={onSelect} />
      </div>

      <main className={styles.main}>{children}</main>
    </div>
  );
}
