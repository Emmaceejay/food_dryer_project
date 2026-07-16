import type { CycleState } from '../../../types/wire';
import type { CommandPublisher } from '../../../mqtt/commands';
import { Button } from '../../../components/Button';
import styles from './CycleControlBar.module.css';

interface CycleControlBarProps {
  cycleState: CycleState | undefined;
  commands: CommandPublisher | undefined;
  disabled: boolean;
}

export function CycleControlBar({ cycleState, commands, disabled }: CycleControlBarProps) {
  const canStart = cycleState === undefined || cycleState === 'idle' || cycleState === 'completed' || cycleState === 'stopped';
  const canPause = cycleState === 'running';
  const canResume = cycleState === 'paused' || cycleState === 'interrupted';
  const canStop = cycleState === 'running' || cycleState === 'paused';

  return (
    <div className={styles.bar}>
      {canStart && (
        <Button variant="primary" disabled={disabled} onClick={() => commands?.startCycle()}>
          ▶ Start
        </Button>
      )}
      {canPause && (
        <Button disabled={disabled} onClick={() => commands?.pauseCycle()}>
          ⏸ Pause
        </Button>
      )}
      {canResume && (
        <Button variant="primary" disabled={disabled} onClick={() => commands?.resumeCycle()}>
          ▶ Resume
        </Button>
      )}
      {canStop && (
        <Button variant="danger" disabled={disabled} onClick={() => commands?.stopCycle()}>
          ■ Stop
        </Button>
      )}
    </div>
  );
}
