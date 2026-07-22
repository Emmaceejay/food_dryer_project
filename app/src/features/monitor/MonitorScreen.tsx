import { useDevice } from '../../state/DeviceContext';
import { useNow } from '../../hooks/useNow';
import { useTelemetryFreshness } from '../../hooks/useTelemetryFreshness';
import { TempHumidityCard } from './components/TempHumidityCard';
import { HeaterCard } from './components/HeaterCard';
import { FanCard } from './components/FanCard';
import { DryProgressCard } from './components/DryProgressCard';
import { PowerConnectivityCard } from './components/PowerConnectivityCard';
import styles from './MonitorScreen.module.css';

/**
 * "How's it doing" telemetry detail — system health (battery/Wi-Fi) and
 * per-component status that isn't needed to operate the dryer day to day
 * (that's the Control screen), but is worth a glance without cluttering
 * the primary control loop.
 */
export function MonitorScreen() {
  const { telemetry, telemetryReceivedAtMs } = useDevice();
  const now = useNow();
  const { isFresh } = useTelemetryFreshness(now);

  // Tick elapsed/remaining locally between ~30s telemetry updates so the
  // timer doesn't look frozen. Must use reception time, not telemetry.ts —
  // the device has no RTC, so its ts is seconds-since-boot, not epoch.
  const driftSec = telemetryReceivedAtMs ? Math.max(0, Math.round((now - telemetryReceivedAtMs) / 1000)) : 0;
  const liveElapsedSec = (telemetry?.elapsed_sec ?? 0) + (telemetry?.cycle_state === 'running' ? driftSec : 0);
  const liveRemainingSec = Math.max(0, (telemetry?.estimated_remaining_sec ?? 0) - driftSec);

  return (
    <div className={styles.screen}>
      <section className={styles.hero}>
        <PowerConnectivityCard
          batteryVoltage={telemetry?.battery_voltage}
          batteryPct={telemetry?.battery_pct}
          batteryCharging={telemetry?.battery_charging}
          wifiRssi={telemetry?.wifi_rssi ?? 0}
        />
      </section>

      <div className={styles.grid}>
        <TempHumidityCard tempInlet={telemetry?.temp_inlet} humidityInlet={telemetry?.humidity_inlet} />
        <HeaterCard
          heater1On={isFresh && (telemetry?.heater1_on ?? false)}
          heater1DutyPct={telemetry?.heater1_duty_pct ?? 0}
          heater2On={isFresh && (telemetry?.heater2_on ?? false)}
          heater2DutyPct={telemetry?.heater2_duty_pct ?? 0}
          heatPhase={telemetry?.heat_phase}
          heaterMode={telemetry?.heater_mode}
        />
        <FanCard running={isFresh && (telemetry?.fan1_speed_pct ?? 0) > 0} />
        <DryProgressCard
          dryProgressPct={telemetry?.dry_progress_pct ?? 0}
          moistureDeltaGm3={telemetry?.moisture_delta_gm3 ?? null}
          dryDoneThresholdGm3={telemetry?.dry_done_threshold_gm3 ?? 0}
          elapsedSec={liveElapsedSec}
          estimatedRemainingSec={liveRemainingSec}
        />
      </div>
    </div>
  );
}
