import { useState } from 'react';
import { StatCard } from '../../../components/StatCard';
import type { CommandPublisher } from '../../../mqtt/commands';
import { formatRpm } from '../../../lib/format';
import styles from './FanCard.module.css';

interface FanCardProps {
  speedPct: number;
  rpm: number;
  commands: CommandPublisher | undefined;
  disabled: boolean;
}

export function FanCard({ speedPct, rpm, commands, disabled }: FanCardProps) {
  const [manual, setManual] = useState(false);
  const [sliderValue, setSliderValue] = useState(speedPct);

  return (
    <StatCard title="Exhaust Fan">
      <div className={styles.row}>
        <span className={`${styles.value} tabular-nums`}>{speedPct}%</span>
        <span className={styles.sub}>{formatRpm(rpm)}</span>
      </div>
      <div className={styles.controls}>
        <label className={styles.toggle}>
          <input
            type="checkbox"
            checked={manual}
            disabled={disabled}
            onChange={(e) => {
              const isManual = e.target.checked;
              setManual(isManual);
              if (!isManual) commands?.setFan1Auto();
            }}
          />
          Manual
        </label>
        {manual && (
          <input
            type="range"
            min={0}
            max={100}
            value={sliderValue}
            disabled={disabled}
            onChange={(e) => setSliderValue(Number(e.target.value))}
            onMouseUp={() => commands?.setFan1Manual(sliderValue)}
            onTouchEnd={() => commands?.setFan1Manual(sliderValue)}
            className={styles.slider}
          />
        )}
      </div>
    </StatCard>
  );
}
