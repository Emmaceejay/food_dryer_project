import { StatCard } from '../../../components/StatCard';
import { Badge } from '../../../components/Badge';
import { FanIcon } from '../../../components/icons/FanIcon';
import type { HeatPhase, HeaterMode } from '../../../types/wire';
import { formatPct } from '../../../lib/format';
import styles from './HeaterCard.module.css';

interface HeaterCardProps {
  heater1On: boolean;
  heater1DutyPct: number;
  heater2On: boolean;
  heater2DutyPct: number;
  heatPhase: HeatPhase | undefined;
  heaterMode: HeaterMode | undefined;
}

const MODE_LABEL: Record<HeaterMode, string> = {
  auto: 'Auto',
  boost: 'Fast Heat',
  power_saver: 'Power Save',
};

export function HeaterCard({
  heater1On,
  heater1DutyPct,
  heater2On,
  heater2DutyPct,
  heatPhase,
  heaterMode,
}: HeaterCardProps) {
  // The boost unit is only ever a candidate in Auto mode (temperature-
  // driven) — Power Save pins the phase to MAINTAIN and never engages it
  // (see evaluateHeatPhase() in main.cpp). Showing it as "LOCKED" rather
  // than a plain "OFF" makes that distinction visible instead of looking
  // like it just happens to be off right now.
  const boostLocked = heaterMode === 'power_saver' && !heater2On;

  const summary = heater1On && heater2On
    ? 'Both units running'
    : heater1On
      ? 'Power-saver unit running'
      : heater2On
        ? 'Boost unit running'
        : 'All units off';

  return (
    <StatCard
      title="Heater + Fan Units"
      footer={
        <div className={styles.footerRow}>
          {heaterMode && <Badge tone="neutral">Mode: {MODE_LABEL[heaterMode]}</Badge>}
          {heatPhase && (
            <Badge tone={heatPhase === 'boost' ? 'accent' : 'good'}>
              {heatPhase === 'boost' ? 'Boost phase' : 'Maintain phase'}
            </Badge>
          )}
        </div>
      }
    >
      <div className={styles.summary}>{summary}</div>
      <div className={styles.row}>
        <div className={`${styles.unit} ${heater1On ? styles.unitOn : ''}`}>
          <FanIcon spinning={heater1On} className={styles.icon} />
          <span className={styles.label}>Power-saver</span>
          <span className={`${styles.state} tabular-nums`}>{heater1On ? 'ON' : 'OFF'}</span>
          <span className={styles.sub}>{formatPct(heater1DutyPct)} duty</span>
        </div>
        <div className={`${styles.unit} ${heater2On ? styles.unitOn : ''} ${boostLocked ? styles.unitLocked : ''}`}>
          <FanIcon spinning={heater2On} className={styles.icon} />
          <span className={styles.label}>Boost</span>
          <span className={`${styles.state} tabular-nums`}>{heater2On ? 'ON' : boostLocked ? 'LOCKED' : 'OFF'}</span>
          <span className={styles.sub}>{formatPct(heater2DutyPct)} duty</span>
        </div>
      </div>
    </StatCard>
  );
}
