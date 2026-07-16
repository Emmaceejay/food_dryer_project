import { useState } from 'react';
import { useLiveQuery } from 'dexie-react-hooks';
import { db } from '../../db/schema';
import { formatAlertName, formatCycleState, formatDateTime } from '../../lib/format';
import { RunList } from './components/RunList';
import { RunDetail } from './components/RunDetail';
import styles from './HistoryScreen.module.css';

const RECENT_LIMIT = 25;

export function HistoryScreen() {
  const [selectedRunId, setSelectedRunId] = useState<string | undefined>(undefined);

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

  return (
    <div className={styles.screen}>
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
        {selectedRunId ? (
          <RunDetail runId={selectedRunId} />
        ) : (
          <p className={styles.empty}>Select a run on the left to see its detail.</p>
        )}
      </div>
    </div>
  );
}
