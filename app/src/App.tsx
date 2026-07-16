import { useEffect, useState } from 'react';
import { PairingProvider, usePairing } from './state/PairingContext';
import { ConnectionProvider } from './state/ConnectionContext';
import { DeviceProvider } from './state/DeviceContext';
import { useRunTracker } from './state/useRunTracker';
import { startRetentionSchedule } from './db/retention';
import { AppShell } from './components/layout/AppShell';
import type { ScreenId } from './components/layout/NavBar';
import { DashboardScreen } from './features/dashboard/DashboardScreen';
import { HistoryScreen } from './features/history/HistoryScreen';
import { SettingsScreen } from './features/settings/SettingsScreen';

function AppInner() {
  const { config, loading } = usePairing();
  const [screen, setScreen] = useState<ScreenId>('dashboard');

  useRunTracker();

  useEffect(() => {
    startRetentionSchedule();
  }, []);

  useEffect(() => {
    if (!loading && !config) setScreen('settings');
  }, [loading, config]);

  if (loading) return null;

  return (
    <AppShell active={screen} onSelect={setScreen}>
      {!config ? (
        <SettingsScreen />
      ) : (
        <>
          {screen === 'dashboard' && <DashboardScreen />}
          {screen === 'history' && <HistoryScreen />}
          {screen === 'settings' && <SettingsScreen />}
        </>
      )}
    </AppShell>
  );
}

export function App() {
  return (
    <PairingProvider>
      <ConnectionProvider>
        <DeviceProvider>
          <AppInner />
        </DeviceProvider>
      </ConnectionProvider>
    </PairingProvider>
  );
}
