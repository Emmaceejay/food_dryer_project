import { useState } from 'react';
import { db } from '../../../db/schema';
import { usePairing } from '../../../state/PairingContext';
import { Button } from '../../../components/Button';
import styles from './DangerZone.module.css';

export function DangerZone() {
  const { forgetDevice } = usePairing();
  const [confirmClear, setConfirmClear] = useState(false);
  const [confirmForget, setConfirmForget] = useState(false);

  async function clearHistory() {
    await Promise.all([db.telemetry.clear(), db.runs.clear(), db.alerts.clear(), db.statusLog.clear()]);
    setConfirmClear(false);
  }

  async function handleForget() {
    await forgetDevice();
    setConfirmForget(false);
  }

  return (
    <div className={styles.zone}>
      <div className={styles.item}>
        <div>
          <p className={styles.title}>Clear local history</p>
          <p className={styles.desc}>
            Deletes stored telemetry, run history, and alert history from this browser.
            Pairing settings are kept.
          </p>
        </div>
        {confirmClear ? (
          <div className={styles.confirmRow}>
            <span>Are you sure?</span>
            <Button variant="danger" onClick={clearHistory}>
              Yes, clear
            </Button>
            <Button onClick={() => setConfirmClear(false)}>Cancel</Button>
          </div>
        ) : (
          <Button variant="danger" onClick={() => setConfirmClear(true)}>
            Clear history
          </Button>
        )}
      </div>

      <div className={styles.item}>
        <div>
          <p className={styles.title}>Forget device</p>
          <p className={styles.desc}>
            Removes the stored broker connection, device id, and auth token. You'll need to
            pair again to reconnect. Local history is kept.
          </p>
        </div>
        {confirmForget ? (
          <div className={styles.confirmRow}>
            <span>Are you sure?</span>
            <Button variant="danger" onClick={handleForget}>
              Yes, forget
            </Button>
            <Button onClick={() => setConfirmForget(false)}>Cancel</Button>
          </div>
        ) : (
          <Button variant="danger" onClick={() => setConfirmForget(true)}>
            Forget device
          </Button>
        )}
      </div>
    </div>
  );
}
