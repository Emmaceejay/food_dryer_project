import { createContext, useContext, useEffect, useMemo, useRef, useState, type ReactNode } from 'react';
import { DryerMqttClient, type ConnState } from '../mqtt/client';
import { createCommandPublisher, type CommandPublisher } from '../mqtt/commands';
import { BROKER_CONFIG, DEVICE_ID } from '../config/env';

interface ConnectionContextValue {
  connState: ConnState;
  client: DryerMqttClient;
  commands: CommandPublisher;
}

const ConnectionContext = createContext<ConnectionContextValue | undefined>(undefined);

export function ConnectionProvider({ children }: { children: ReactNode }) {
  const clientRef = useRef<DryerMqttClient | undefined>(undefined);
  if (!clientRef.current) clientRef.current = new DryerMqttClient();
  const client = clientRef.current;

  const [connState, setConnState] = useState<ConnState>(client.getState());

  useEffect(() => client.onState(setConnState), [client]);

  useEffect(() => {
    if (!DEVICE_ID) return;
    client.connect({ ...BROKER_CONFIG, deviceId: DEVICE_ID });
    return () => client.disconnect();
  }, [client]);

  const commands = useMemo(() => createCommandPublisher(client, DEVICE_ID), [client]);

  const value: ConnectionContextValue = { connState, client, commands };

  return <ConnectionContext.Provider value={value}>{children}</ConnectionContext.Provider>;
}

export function useConnection(): ConnectionContextValue {
  const ctx = useContext(ConnectionContext);
  if (!ctx) throw new Error('useConnection must be used within a ConnectionProvider');
  return ctx;
}
