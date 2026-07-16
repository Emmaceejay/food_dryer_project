import { usePairing } from '../../state/PairingContext';
import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import { PairingForm } from './components/PairingForm';
import { DeviceInfoCard } from './components/DeviceInfoCard';
import { ProfileEditor } from './components/ProfileEditor';
import { DangerZone } from './components/DangerZone';
import styles from './SettingsScreen.module.css';

export function SettingsScreen() {
  const { config, savePairing } = usePairing();
  const { commands } = useConnection();
  const { announce } = useDevice();

  return (
    <div className={styles.screen}>
      <section className={styles.section}>
        <h2 className={styles.heading}>Pairing</h2>
        <PairingForm initial={config} onSave={savePairing} />
      </section>

      <section className={styles.section}>
        <h2 className={styles.heading}>Device</h2>
        <DeviceInfoCard announce={announce} />
      </section>

      <section className={styles.section}>
        <h2 className={styles.heading}>Custom profiles</h2>
        <p className={styles.note}>Firmware remains the authoritative validator — this is a friendlier first check.</p>
        <ProfileEditor commands={commands} authToken={config?.authToken} />
      </section>

      <section className={styles.section}>
        <h2 className={styles.heading}>Danger zone</h2>
        <DangerZone />
      </section>
    </div>
  );
}
