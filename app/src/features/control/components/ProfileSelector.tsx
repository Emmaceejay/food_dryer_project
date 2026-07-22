import type { CommandPublisher } from '../../../mqtt/commands';
import { formatProfileLabel } from '../../../lib/format';
import styles from './ProfileSelector.module.css';

const BUILTIN_PROFILES = ['fruit', 'vegetable', 'meat', 'fish'];

interface ProfileSelectorProps {
  activeProfile: string | undefined;
  commands: CommandPublisher | undefined;
  disabled: boolean;
}

export function ProfileSelector({ activeProfile, commands, disabled }: ProfileSelectorProps) {
  return (
    <div className={styles.segmented} role="group" aria-label="Drying profile">
      {BUILTIN_PROFILES.map((id) => (
        <button
          key={id}
          type="button"
          className={`${styles.segment} ${activeProfile === id ? styles.active : ''}`}
          disabled={disabled}
          onClick={() => commands?.setProfile(id)}
        >
          {formatProfileLabel(id)}
        </button>
      ))}
    </div>
  );
}
