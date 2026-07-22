import { useConnection } from '../../state/ConnectionContext';
import { useDevice } from '../../state/DeviceContext';
import { useNow } from '../../hooks/useNow';
import { useTelemetryFreshness } from '../../hooks/useTelemetryFreshness';
import { GaugeDial } from '../../components/GaugeDial';
import { RangeSlider } from '../../components/RangeSlider';
import { ToggleDial } from '../../components/ToggleDial';
import { ProfileSelector } from './components/ProfileSelector';
import { HeaterModeSelector } from './components/HeaterModeSelector';
import styles from './ControlScreen.module.css';

const TEMP_GAUGE_MIN = 15;
const TEMP_GAUGE_MAX = 90;
const TARGET_TEMP_MIN = 35;
const TARGET_TEMP_MAX = 80;
const DEFAULT_TARGET_TEMP = 57.5;

/**
 * Core "operate the dryer" loop — the two things a user is here to do:
 * see the chamber temp/moisture at a glance, and drive the cycle
 * (target temp, heater mode, profile, start/pause/resume/stop). System
 * health (battery/Wi-Fi) and per-component telemetry detail live on the
 * Monitor screen instead, so this stays lean.
 */
export function ControlScreen() {
  const { commands, connState } = useConnection();
  const { telemetry } = useDevice();
  const now = useNow();
  const { cycleState } = useTelemetryFreshness(now);

  // Controls stay clickable regardless of whether telemetry has arrived
  // yet — only the MQTT connection itself gates them, since a command can
  // still reach a connected broker/device before the first telemetry
  // snapshot lands.
  const commandsDisabled = connState !== 'connected';

  const powerOn = cycleState === 'running' || cycleState === 'paused';
  const showPause = cycleState === 'running';
  const showResume = cycleState === 'paused' || cycleState === 'interrupted';

  return (
    <div className={styles.screen}>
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
    </div>
  );
}
