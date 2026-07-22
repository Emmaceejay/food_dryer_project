import { useEffect, useState } from 'react';
import { ConnectionProvider, useConnection } from './state/ConnectionContext';
import { DeviceProvider, useDevice } from './state/DeviceContext';
import { useRunTracker } from './state/useRunTracker';
import { startRetentionSchedule } from './db/retention';
import { AppShell } from './components/layout/AppShell';
import { AlertBanner } from './components/AlertBanner';
import type { ScreenId } from './components/layout/NavBar';
import { ControlScreen } from './features/control/ControlScreen';
import { MonitorScreen } from './features/monitor/MonitorScreen';
import { ReportScreen } from './features/report/ReportScreen';

function AppInner() {
  const [screen, setScreen] = useState<ScreenId>('control');
  const { commands, connState } = useConnection();
  const { telemetry } = useDevice();

  useRunTracker();

  useEffect(() => {
    startRetentionSchedule();
  }, []);

  return (
    <AppShell active={screen} onSelect={setScreen}>
      {/* Shared across every tab, not just Control — alerts are safety-
          critical and must stay visible regardless of which screen the
          user is currently on. */}
      <AlertBanner
        alerts={telemetry?.alerts_active ?? []}
        onAcknowledge={() => commands?.ackAlerts()}
        disabled={connState !== 'connected'}
      />
      {screen === 'control' && <ControlScreen />}
      {screen === 'monitor' && <MonitorScreen />}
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
