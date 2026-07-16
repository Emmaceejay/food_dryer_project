import { useLiveQuery } from 'dexie-react-hooks';
import { telemetryForRun } from '../../../db/repositories/telemetryRepo';
import { alertsForRun } from '../../../db/repositories/alertsRepo';
import { getRun } from '../../../db/repositories/runsRepo';
import { TelemetryChart, type ChartSeries } from './TelemetryChart';
import { AlertLog } from './AlertLog';
import { formatDateTime, formatDuration, formatProfileLabel } from '../../../lib/format';
import { CHART_SERIES_1, CHART_SERIES_2 } from '../../../lib/palette';
import styles from './RunDetail.module.css';

const TEMP_SERIES: ChartSeries[] = [
  { key: 'tempInlet', label: 'Inlet', unit: '°C', color: CHART_SERIES_1, getValue: (r) => r.tempInlet },
  { key: 'tempChamber', label: 'Chamber', unit: '°C', color: CHART_SERIES_2, getValue: (r) => r.tempChamber },
];

const HUMIDITY_SERIES: ChartSeries[] = [
  { key: 'humidityInlet', label: 'Inlet', unit: '%RH', color: CHART_SERIES_1, getValue: (r) => r.humidityInlet },
  { key: 'humidityChamber', label: 'Chamber', unit: '%RH', color: CHART_SERIES_2, getValue: (r) => r.humidityChamber },
];

const DUTY_SERIES: ChartSeries[] = [
  { key: 'heater1DutyPct', label: 'Power-saver duty', unit: '%', color: CHART_SERIES_1, getValue: (r) => r.heater1DutyPct },
  { key: 'heater2DutyPct', label: 'Boost duty', unit: '%', color: CHART_SERIES_2, getValue: (r) => r.heater2DutyPct },
];

export function RunDetail({ runId }: { runId: string }) {
  const run = useLiveQuery(() => getRun(runId), [runId]);
  const telemetry = useLiveQuery(() => telemetryForRun(runId), [runId]);
  const alerts = useLiveQuery(() => alertsForRun(runId), [runId]);

  if (!run) return <p className={styles.empty}>Loading run…</p>;

  const durationSec = ((run.endedAt ?? Date.now()) - run.startedAt) / 1000;

  return (
    <div className={styles.wrap}>
      <div className={styles.header}>
        <h2 className={styles.title}>{formatProfileLabel(run.profileId)} batch</h2>
        <p className={styles.meta}>
          Started {formatDateTime(run.startedAt)} · Duration {formatDuration(durationSec)} · Target{' '}
          {run.targetTemp.toFixed(1)}°C
          {run.outcome && <> · {run.outcome}</>}
        </p>
      </div>

      <TelemetryChart title="Temperature" rows={telemetry ?? []} series={TEMP_SERIES} />
      <TelemetryChart title="Humidity" rows={telemetry ?? []} series={HUMIDITY_SERIES} />
      <TelemetryChart title="Heater duty cycle" rows={telemetry ?? []} series={DUTY_SERIES} />

      <div className={styles.alerts}>
        <h3 className={styles.subTitle}>Alerts during this run</h3>
        <AlertLog alerts={alerts ?? []} />
      </div>
    </div>
  );
}
