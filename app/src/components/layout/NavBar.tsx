import styles from './NavBar.module.css';

export type ScreenId = 'dashboard' | 'history' | 'settings';

const TABS: { id: ScreenId; label: string }[] = [
  { id: 'dashboard', label: 'Dashboard' },
  { id: 'history', label: 'History' },
  { id: 'settings', label: 'Settings' },
];

interface NavBarProps {
  active: ScreenId;
  onSelect: (screen: ScreenId) => void;
}

export function NavBar({ active, onSelect }: NavBarProps) {
  return (
    <nav className={styles.nav} aria-label="Primary">
      {TABS.map((tab) => (
        <button
          key={tab.id}
          type="button"
          className={`${styles.tab} ${active === tab.id ? styles.active : ''}`}
          aria-current={active === tab.id ? 'page' : undefined}
          onClick={() => onSelect(tab.id)}
        >
          {tab.label}
        </button>
      ))}
    </nav>
  );
}
