import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import { useNow } from '../../hooks/useNow';
import { AlertBanner } from '../../components/AlertBanner';
import { GaugeDial } from '../../components/GaugeDial';
import { RangeSlider } from '../../components/RangeSlider';
import { ToggleDial } from '../../components/ToggleDial';
import { ProfileSelector } from './components/ProfileSelector';
import { HeaterModeSelector } from './components/HeaterModeSelector';
import { TempHumidityCard } from './components/TempHumidityCard';
import { HeaterCard } from './components/HeaterCard';
import { FanCard } from './components/FanCard';
import { DryProgressCard } from './components/DryProgressCard';
import { PowerConnectivityCard } from './components/PowerConnectivityCard';
import styles from './DashboardScreen.module.css';

const TEMP_GAUGE_MIN = 15;
const TEMP_GAUGE_MAX = 90;
const TARGET_TEMP_MIN = 35;
const TARGET_TEMP_MAX = 80;
const DEFAULT_TARGET_TEMP = 57.5;

export function DashboardScreen() {
  const { commands, connState } = useConnection();
  const { telemetry, telemetryReceivedAtMs, deviceOnline } = useDevice();
  const now = useNow();

  // The dashboard always renders its full structure — gauges, sliders,
  // toggles, every card — even with no live data, so the app never looks
  // blank (before first connect, or whenever the dryer is simply off).
  // Every value below falls back to a neutral placeholder. Controls stay
  // clickable regardless of whether telemetry has arrived yet — only the
  // MQTT connection itself gates them, since a command can still reach a
  // connected broker/device before the first telemetry snapshot lands.
  const commandsDisabled = connState !== 'connected';

  // Tick elapsed/remaining locally between ~30s telemetry updates so the
  // timer doesn't look frozen. Must use reception time, not telemetry.ts —
  // the device has no RTC, so its ts is seconds-since-boot, not epoch.
  const driftSec = telemetryReceivedAtMs ? Math.max(0, Math.round((now - telemetryReceivedAtMs) / 1000)) : 0;
  const liveElapsedSec = (telemetry?.elapsed_sec ?? 0) + (telemetry?.cycle_state === 'running' ? driftSec : 0);
  const liveRemainingSec = Math.max(0, (telemetry?.estimated_remaining_sec ?? 0) - driftSec);

  const powerOn = telemetry ? telemetry.cycle_state === 'running' || telemetry.cycle_state === 'paused' : false;
  const showPause = telemetry?.cycle_state === 'running';
  const showResume = telemetry?.cycle_state === 'paused' || telemetry?.cycle_state === 'interrupted';
  // Telemetry is retained on the broker, so a stale snapshot can arrive
  // immediately even while the device itself is offline — flag that clearly
  // rather than presenting old numbers as live.
  const isStale = deviceOnline === false;

  return (
    <div className={styles.screen}>
      {isStale && (
        <div className={styles.staleBanner}>
          Device offline — showing last known reading
          {telemetryReceivedAtMs && ` from ${new Date(telemetryReceivedAtMs).toLocaleTimeString()}`}
        </div>
      )}

      <AlertBanner
        alerts={telemetry?.alerts_active ?? []}
        onAcknowledge={() => commands?.ackAlerts()}
        disabled={commandsDisabled}
      />

      <section className={styles.hero}>
        <div className={styles.gaugeRow}>
          <GaugeDial label="Chamber Temp" value={telemetry?.temp_chamber} min={TEMP_GAUGE_MIN} max={TEMP_GAUGE_MAX} unit="°C" />
          <GaugeDial label="Chamber Moisture" value={telemetry?.humidity_chamber} min={0} max={100} unit="%" decimals={0} />
        </div>

        <RangeSlider
          label="Set Temperature"
          min={TARGET_TEMP_MIN}
          max={TARGET_TEMP_MAX}
          value={Math.round(telemetry?.target_temp ?? DEFAULT_TARGET_TEMP)}
          unit="°"
          disabled={commandsDisabled}
          onCommit={(v) => commands?.setTargetTemp(v)}
        />

        <HeaterModeSelector
          mode={telemetry?.heater_mode}
          disabled={commandsDisabled}
          onSelect={(mode) => commands?.setHeaterMode(mode)}
        />

        <div className={styles.toggleRow}>
          <ToggleDial
            label="Power"
            on={powerOn}
            disabled={commandsDisabled}
            onToggle={() => (powerOn ? commands?.stopCycle() : commands?.startCycle())}
          />
        </div>

        {(showPause || showResume) && (
          <div className={styles.pauseResumeRow}>
            {showPause && (
              <button type="button" className={styles.linkBtn} disabled={commandsDisabled} onClick={() => commands?.pauseCycle()}>
                Pause
              </button>
            )}
            {showResume && (
              <button type="button" className={styles.linkBtn} disabled={commandsDisabled} onClick={() => commands?.resumeCycle()}>
                Resume
              </button>
            )}
          </div>
        )}
      </section>

      <ProfileSelector activeProfile={telemetry?.active_profile} commands={commands} disabled={commandsDisabled} />

      <div className={styles.grid}>
        <TempHumidityCard tempInlet={telemetry?.temp_inlet} humidityInlet={telemetry?.humidity_inlet} />
        <HeaterCard
          heater1On={telemetry?.heater1_on ?? false}
          heater1DutyPct={telemetry?.heater1_duty_pct ?? 0}
          heater2On={telemetry?.heater2_on ?? false}
          heater2DutyPct={telemetry?.heater2_duty_pct ?? 0}
          heatPhase={telemetry?.heat_phase}
        />
        <FanCard running={(telemetry?.fan1_speed_pct ?? 0) > 0} rpm={telemetry?.fan1_rpm ?? -1} />
        <DryProgressCard
          dryProgressPct={telemetry?.dry_progress_pct ?? 0}
          moistureDeltaGm3={telemetry?.moisture_delta_gm3 ?? null}
          dryDoneThresholdGm3={telemetry?.dry_done_threshold_gm3 ?? 0}
          elapsedSec={liveElapsedSec}
          estimatedRemainingSec={liveRemainingSec}
        />
        <PowerConnectivityCard batteryVoltage={telemetry?.battery_voltage} wifiRssi={telemetry?.wifi_rssi ?? 0} />
      </div>
    </div>
  );
}
