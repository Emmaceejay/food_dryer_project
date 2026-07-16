import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import { useNow } from '../../hooks/useNow';
import { AlertBanner } from '../../components/AlertBanner';
import { CycleControlBar } from './components/CycleControlBar';
import { ProfileSelector } from './components/ProfileSelector';
import { TempHumidityCard } from './components/TempHumidityCard';
import { HeaterCard } from './components/HeaterCard';
import { FanCard } from './components/FanCard';
import { DryProgressCard } from './components/DryProgressCard';
import { PowerConnectivityCard } from './components/PowerConnectivityCard';
import styles from './DashboardScreen.module.css';

export function DashboardScreen() {
  const { commands, connState } = useConnection();
  const { telemetry } = useDevice();
  const now = useNow();

  const commandsDisabled = connState !== 'connected';

  // Tick elapsed/remaining locally between ~30s telemetry updates so the
  // timer doesn't look frozen.
  const receivedAtMs = telemetry ? telemetry.ts * 1000 : undefined;
  const driftSec = receivedAtMs ? Math.max(0, Math.round((now - receivedAtMs) / 1000)) : 0;
  const liveElapsedSec = (telemetry?.elapsed_sec ?? 0) + (telemetry?.cycle_state === 'running' ? driftSec : 0);
  const liveRemainingSec = Math.max(0, (telemetry?.estimated_remaining_sec ?? 0) - driftSec);

  if (!telemetry) {
    return (
      <div className={styles.skeleton}>
        <p>Waiting for telemetry from the device…</p>
        <p className={styles.hint}>This can take up to ~30 seconds after connecting.</p>
      </div>
    );
  }

  return (
    <div className={styles.screen}>
      <AlertBanner
        alerts={telemetry.alerts_active}
        onAcknowledge={() => commands?.ackAlerts()}
        disabled={commandsDisabled}
      />

      <div className={styles.controlsRow}>
        <CycleControlBar cycleState={telemetry.cycle_state} commands={commands} disabled={commandsDisabled} />
        <ProfileSelector
          activeProfile={telemetry.active_profile}
          targetTemp={telemetry.target_temp}
          commands={commands}
          disabled={commandsDisabled}
        />
      </div>

      <div className={styles.grid}>
        <TempHumidityCard
          tempInlet={telemetry.temp_inlet}
          humidityInlet={telemetry.humidity_inlet}
          tempChamber={telemetry.temp_chamber}
          humidityChamber={telemetry.humidity_chamber}
        />
        <HeaterCard
          heater1On={telemetry.heater1_on}
          heater1DutyPct={telemetry.heater1_duty_pct}
          heater2On={telemetry.heater2_on}
          heater2DutyPct={telemetry.heater2_duty_pct}
          heatPhase={telemetry.heat_phase}
        />
        <FanCard speedPct={telemetry.fan1_speed_pct} rpm={telemetry.fan1_rpm} commands={commands} disabled={commandsDisabled} />
        <DryProgressCard
          dryProgressPct={telemetry.dry_progress_pct}
          moistureDeltaGm3={telemetry.moisture_delta_gm3}
          dryDoneThresholdGm3={telemetry.dry_done_threshold_gm3}
          elapsedSec={liveElapsedSec}
          estimatedRemainingSec={liveRemainingSec}
        />
        <PowerConnectivityCard batteryVoltage={telemetry.battery_voltage} wifiRssi={telemetry.wifi_rssi} />
      </div>
    </div>
  );
}
