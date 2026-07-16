import { useLiveQuery } from 'dexie-react-hooks';
import { listRuns } from '../../../db/repositories/runsRepo';
import { Badge } from '../../../components/Badge';
import { formatDateTime, formatDuration, formatProfileLabel } from '../../../lib/format';
import styles from './RunList.module.css';

const OUTCOME_TONE = {
  completed: 'good',
  stopped: 'neutral',
  interrupted: 'warning',
} as const;

interface RunListProps {
  selectedId: string | undefined;
  onSelect: (id: string) => void;
}

export function RunList({ selectedId, onSelect }: RunListProps) {
  const runs = useLiveQuery(listRuns, []);

  if (runs === undefined) return <p className={styles.empty}>Loading…</p>;
  if (runs.length === 0) return <p className={styles.empty}>No runs recorded yet.</p>;

  return (
    <ul className={styles.list}>
      {runs.map((run) => {
        const durationSec = ((run.endedAt ?? Date.now()) - run.startedAt) / 1000;
        return (
          <li key={run.id}>
            <button
              type="button"
              className={`${styles.row} ${selectedId === run.id ? styles.selected : ''}`}
              onClick={() => onSelect(run.id)}
            >
              <span className={styles.date}>{formatDateTime(run.startedAt)}</span>
              <span className={styles.profile}>{formatProfileLabel(run.profileId)}</span>
              <span className={styles.duration}>{formatDuration(durationSec)}</span>
              <Badge tone={run.outcome ? OUTCOME_TONE[run.outcome] : 'accent'}>
                {run.outcome ?? 'in progress'}
              </Badge>
            </button>
          </li>
        );
      })}
    </ul>
  );
}
