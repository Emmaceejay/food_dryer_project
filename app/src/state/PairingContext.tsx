import { createContext, useContext, useEffect, useState, type ReactNode } from 'react';
import type { ConnectionConfig } from '../types/domain';
import { clearConnectionConfig, loadConnectionConfig, saveConnectionConfig } from '../db/repositories/settingsRepo';

interface PairingContextValue {
  config: ConnectionConfig | undefined;
  loading: boolean;
  savePairing: (cfg: ConnectionConfig) => Promise<void>;
  forgetDevice: () => Promise<void>;
}

const PairingContext = createContext<PairingContextValue | undefined>(undefined);

export function PairingProvider({ children }: { children: ReactNode }) {
  const [config, setConfig] = useState<ConnectionConfig | undefined>(undefined);
  const [loading, setLoading] = useState(true);

  useEffect(() => {
    void loadConnectionConfig().then((cfg) => {
      setConfig(cfg);
      setLoading(false);
    });
  }, []);

  async function savePairing(cfg: ConnectionConfig) {
    await saveConnectionConfig(cfg);
    setConfig(cfg);
  }

  async function forgetDevice() {
    await clearConnectionConfig();
    setConfig(undefined);
  }

  return (
    <PairingContext.Provider value={{ config, loading, savePairing, forgetDevice }}>
      {children}
    </PairingContext.Provider>
  );
}

export function usePairing(): PairingContextValue {
  const ctx = useContext(PairingContext);
  if (!ctx) throw new Error('usePairing must be used within a PairingProvider');
  return ctx;
}
