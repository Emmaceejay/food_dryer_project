import { createContext, useContext, useEffect, useMemo, useRef, useState, type ReactNode } from 'react';
import { DryerMqttClient, type ConnState } from '../mqtt/client';
import { createCommandPublisher, type CommandPublisher } from '../mqtt/commands';
import { BROKER_CONFIG } from '../config/env';

interface ConnectionContextValue {
  connState: ConnState;
  client: DryerMqttClient;
  commands: CommandPublisher;
  /** Auto-detected from `devices/+/status` — see DryerMqttClient. Undefined
   *  until some device has actually reported itself online. */
  deviceId: string | undefined;
}

const ConnectionContext = createContext<ConnectionContextValue | undefined>(undefined);

export function ConnectionProvider({ children }: { children: ReactNode }) {
  const clientRef = useRef<DryerMqttClient | undefined>(undefined);
  if (!clientRef.current) clientRef.current = new DryerMqttClient();
  const client = clientRef.current;

  const [connState, setConnState] = useState<ConnState>(client.getState());
  const [deviceId, setDeviceId] = useState<string | undefined>(client.getDeviceId());

  useEffect(() => client.onState(setConnState), [client]);
  useEffect(() => client.onDeviceChange(setDeviceId), [client]);

  useEffect(() => {
    client.connect(BROKER_CONFIG);
    return () => client.disconnect();
  }, [client]);

  const commands = useMemo(() => createCommandPublisher(client), [client]);

  const value: ConnectionContextValue = { connState, client, commands, deviceId };

  return <ConnectionContext.Provider value={value}>{children}</ConnectionContext.Provider>;
}

export function useConnection(): ConnectionContextValue {
  const ctx = useContext(ConnectionContext);
  if (!ctx) throw new Error('useConnection must be used within a ConnectionProvider');
  return ctx;
}
