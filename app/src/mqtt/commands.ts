import type { DryerMqttClient } from './client';
import { deviceTopics } from './topics';
import type { CommandPayload, HeaterMode, ProfileId } from '../types/wire';

/** Builders for the `command` topic — start/stop, profile, target temp, heater mode, alerts. */
export function createCommandPublisher(client: DryerMqttClient, deviceId: string) {
  const topics = deviceTopics(deviceId);

  function send(payload: CommandPayload): void {
    client.publish(topics.command, payload);
  }

  return {
    startCycle: () => send({ cycle_action: 'start' }),
    pauseCycle: () => send({ cycle_action: 'pause' }),
    resumeCycle: () => send({ cycle_action: 'resume' }),
    stopCycle: () => send({ cycle_action: 'stop' }),
    ackAlerts: () => send({ ack_alerts: true }),
    setProfile: (profileId: ProfileId) => send({ set_profile: profileId }),
    setTargetTemp: (tempC: number) => send({ set_target_temp: tempC }),
    setHeaterMode: (mode: HeaterMode) => send({ heater_mode: mode }),
  };
}

export type CommandPublisher = ReturnType<typeof createCommandPublisher>;
