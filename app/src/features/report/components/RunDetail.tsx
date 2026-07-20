import { useLiveQuery } from 'dexie-react-hooks';
import { telemetryForRun } from '../../../db/repositories/telemetryRepo';
import { alertsForRun } from '../../../db/repositories/alertsRepo';
import { getRun } from '../../../db/repositories/runsRepo';
import { TelemetryChart } from './TelemetryChart';
import { TEMP_SERIES, MOISTURE_SERIES, DUTY_SERIES } from './chartSeries';
import { AlertLog } from './AlertLog';
import { formatDateTime, formatDuration, formatProfileLabel } from '../../../lib/format';
import { exportRunTelemetryAsCsv } from '../../../lib/exportData';
import { Button } from '../../../components/Button';
import styles from './RunDetail.module.css';

export function RunDetail({ runId }: { runId: string }) {
  const run = useLiveQuery(() => getRun(runId), [runId]);
  const telemetry = useLiveQuery(() => telemetryForRun(runId), [runId]);
  const alerts = useLiveQuery(() => alertsForRun(runId), [runId]);

  if (!run) return <p className={styles.empty}>Loading run…</p>;

  const durationSec = ((run.endedAt ?? Date.now()) - run.startedAt) / 1000;

  return (
    <div className={styles.wrap}>
      <div className={styles.header}>
        <div>
          <h2 className={styles.title}>{formatProfileLabel(run.profileId)} batch</h2>
          <p className={styles.meta}>
            Started {formatDateTime(run.startedAt)} · Duration {formatDuration(durationSec)} · Target{' '}
            {run.targetTemp.toFixed(1)}°C
            {run.outcome && <> · {run.outcome}</>}
          </p>
        </div>
        <Button
          type="button"
          disabled={!telemetry || telemetry.length === 0}
          onClick={() => telemetry && exportRunTelemetryAsCsv(formatProfileLabel(run.profileId), telemetry)}
        >
          Export CSV
        </Button>
      </div>

      <TelemetryChart title="Temperature" rows={telemetry ?? []} series={TEMP_SERIES} />
      <TelemetryChart title="Moisture" rows={telemetry ?? []} series={MOISTURE_SERIES} />
      <TelemetryChart title="Heater duty cycle" rows={telemetry ?? []} series={DUTY_SERIES} />

      <div className={styles.alerts}>
        <h3 className={styles.subTitle}>Alerts during this run</h3>
        <AlertLog alerts={alerts ?? []} />
      </div>
    </div>
  );
}
