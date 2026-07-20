import { TelemetryChart } from './TelemetryChart';
import { TEMP_SERIES, MOISTURE_SERIES, DUTY_SERIES } from './chartSeries';
import { AlertLog } from './AlertLog';
import styles from './RunDetail.module.css';

const HINT = 'Select a run on the left to see its detail.';

/**
 * Same chart/alert-log shell as RunDetail, permanently visible with no
 * data — so the Report screen always shows its full structure instead of
 * collapsing to a single line of text when nothing is selected yet.
 */
export function EmptyRunDetail() {
  return (
    <div className={styles.wrap}>
      <div className={styles.header}>
        <div>
          <h2 className={styles.title}>No run selected</h2>
          <p className={styles.meta}>{HINT}</p>
        </div>
      </div>

      <TelemetryChart title="Temperature" rows={[]} series={TEMP_SERIES} emptyHint={HINT} />
      <TelemetryChart title="Moisture" rows={[]} series={MOISTURE_SERIES} emptyHint={HINT} />
      <TelemetryChart title="Heater duty cycle" rows={[]} series={DUTY_SERIES} emptyHint={HINT} />

      <div className={styles.alerts}>
        <h3 className={styles.subTitle}>Alerts during this run</h3>
        <AlertLog alerts={[]} />
      </div>
    </div>
  );
}
