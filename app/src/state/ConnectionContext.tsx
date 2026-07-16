import { createContext, useContext, useEffect, useMemo, useRef, useState, type ReactNode } from 'react';
import { DryerMqttClient, type ConnState } from '../mqtt/client';
import { createCommandPublisher, type CommandPublisher } from '../mqtt/commands';
import { usePairing } from './PairingContext';

interface ConnectionContextValue {
  connState: ConnState;
  client: DryerMqttClient;
  commands: CommandPublisher | undefined;
  hasAuthToken: boolean;
}

const ConnectionContext = createContext<ConnectionContextValue | undefined>(undefined);

export function ConnectionProvider({ children }: { children: ReactNode }) {
  const { config } = usePairing();
  const clientRef = useRef<DryerMqttClient | undefined>(undefined);
  if (!clientRef.current) clientRef.current = new DryerMqttClient();
  const client = clientRef.current;

  const [connState, setConnState] = useState<ConnState>(client.getState());

  useEffect(() => client.onState(setConnState), [client]);

  useEffect(() => {
    if (!config) return;
    client.connect(config);
    return () => client.disconnect();
    // Keyed on the serialized config (not the object reference) since it only changes on
    // explicit user pairing actions, not on every render.
  }, [client, JSON.stringify(config)]);

  const commands = useMemo(
    () => (config ? createCommandPublisher(client, config.deviceId) : undefined),
    [client, config?.deviceId],
  );

  const value: ConnectionContextValue = {
    connState,
    client,
    commands,
    hasAuthToken: Boolean(config?.authToken),
  };

  return <ConnectionContext.Provider value={value}>{children}</ConnectionContext.Provider>;
}

export function useConnection(): ConnectionContextValue {
  const ctx = useContext(ConnectionContext);
  if (!ctx) throw new Error('useConnection must be used within a ConnectionProvider');
  return ctx;
}
