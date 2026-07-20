import { useState } from 'react';
import { useLiveQuery } from 'dexie-react-hooks';
import { db } from '../../db/schema';
import { useDevice } from '../../state/DeviceContext';
import { formatAlertName, formatCycleState, formatDateTime } from '../../lib/format';
import { exportAllDataAsJson } from '../../lib/exportData';
import { Button } from '../../components/Button';
import { Badge } from '../../components/Badge';
import { RunList } from './components/RunList';
import { RunDetail } from './components/RunDetail';
import { EmptyRunDetail } from './components/EmptyRunDetail';
import styles from './ReportScreen.module.css';

const RECENT_LIMIT = 25;

export function ReportScreen() {
  const [selectedRunId, setSelectedRunId] = useState<string | undefined>(undefined);
  const [confirmClear, setConfirmClear] = useState(false);
  const { announce } = useDevice();

  const recentActivity = useLiveQuery(async () => {
    const [statusRows, alertRows] = await Promise.all([
      db.statusLog.orderBy('ts').reverse().limit(RECENT_LIMIT).toArray(),
      db.alerts.orderBy('ts').reverse().limit(RECENT_LIMIT).toArray(),
    ]);
    const merged = [
      ...statusRows.map((r) => ({
        ts: r.ts,
        text:
          r.kind === 'cycle_state'
            ? `Cycle → ${formatCycleState(r.value)}`
            : r.kind === 'mqtt_status'
              ? `App connection: ${r.value}`
              : `Device: ${r.value}`,
      })),
      ...alertRows.map((r) => ({
        ts: r.ts,
        text: `${r.state === 'raised' ? 'Alert raised' : 'Alert cleared'}: ${formatAlertName(r.alert)}`,
      })),
    ];
    return merged.sort((a, b) => b.ts - a.ts).slice(0, RECENT_LIMIT);
  }, []);

  async function clearHistory() {
    await Promise.all([db.telemetry.clear(), db.runs.clear(), db.alerts.clear(), db.statusLog.clear()]);
    setSelectedRunId(undefined);
    setConfirmClear(false);
  }

  return (
    <div className={styles.screen}>
      <div className={styles.toolbar}>
        {announce && (
          <div className={styles.deviceInfo}>
            <span>{announce.name}</span>
            <Badge tone="neutral">fw {announce.firmware}</Badge>
          </div>
        )}
        <div className={styles.toolbarActions}>
          <Button type="button" onClick={() => void exportAllDataAsJson()}>
            Export all data
          </Button>
          {confirmClear ? (
            <div className={styles.confirmRow}>
              <span>Delete all local history?</span>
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
      </div>

      <div className={styles.body}>
        <div className={styles.runsColumn}>
          <h2 className={styles.heading}>Past runs</h2>
          <RunList selectedId={selectedRunId} onSelect={setSelectedRunId} />

          <h2 className={styles.heading}>Recent activity</h2>
          <ul className={styles.activity}>
            {(recentActivity ?? []).map((entry, i) => (
              <li key={`${entry.ts}-${i}`} className={styles.activityRow}>
                <span className={styles.activityTime}>{formatDateTime(entry.ts)}</span>
                <span>{entry.text}</span>
              </li>
            ))}
            {recentActivity?.length === 0 && <li className={styles.empty}>No activity recorded yet.</li>}
          </ul>
        </div>

        <div className={styles.detailColumn}>
          {selectedRunId ? <RunDetail runId={selectedRunId} /> : <EmptyRunDetail />}
        </div>
      </div>
    </div>
  );
}
