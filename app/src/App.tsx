import { useEffect, useState } from 'react';
import { ConnectionProvider } from './state/ConnectionContext';
import { DeviceProvider } from './state/DeviceContext';
import { useRunTracker } from './state/useRunTracker';
import { startRetentionSchedule } from './db/retention';
import { AppShell } from './components/layout/AppShell';
import type { ScreenId } from './components/layout/NavBar';
import { DashboardScreen } from './features/dashboard/DashboardScreen';
import { ReportScreen } from './features/report/ReportScreen';

function AppInner() {
  const [screen, setScreen] = useState<ScreenId>('dashboard');

  useRunTracker();

  useEffect(() => {
    startRetentionSchedule();
  }, []);

  return (
    <AppShell active={screen} onSelect={setScreen}>
      {screen === 'dashboard' && <DashboardScreen />}
      {screen === 'report' && <ReportScreen />}
    </AppShell>
  );
}

export function App() {
  return (
    <ConnectionProvider>
      <DeviceProvider>
        <AppInner />
      </DeviceProvider>
    </ConnectionProvider>
  );
}
