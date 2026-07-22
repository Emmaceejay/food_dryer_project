import { useState, type ReactNode } from 'react';
import { NavBar, type ScreenId } from './NavBar';
import { ConnectionStatusPill } from '../ConnectionStatusPill';
import { ThermometerIcon } from '../icons/ThermometerIcon';
import { RefreshIcon } from '../icons/RefreshIcon';
import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import styles from './AppShell.module.css';

interface AppShellProps {
  active: ScreenId;
  onSelect: (screen: ScreenId) => void;
  children: ReactNode;
}

export function AppShell({ active, onSelect, children }: AppShellProps) {
  const { connState, client } = useConnection();
  const { announce, deviceOnline } = useDevice();
  const [refreshing, setRefreshing] = useState(false);

  function handleRefresh() {
    setRefreshing(true);
    client.reconnectNow();
    setTimeout(() => setRefreshing(false), 600);
  }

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
          <ConnectionStatusPill state={connState} deviceOnline={deviceOnline} />
          <button
            type="button"
            className={styles.refreshBtn}
            onClick={handleRefresh}
            aria-label="Refresh connection"
            title="Reconnect and fetch the latest status now"
          >
            <RefreshIcon spinning={refreshing} />
          </button>
        </div>
      </header>

      <div className={styles.navRow}>
        <NavBar active={active} onSelect={onSelect} />
      </div>

      <main className={styles.main}>{children}</main>
    </div>
  );
}
