import type { DryerMqttClient } from './client';
import { deviceTopics } from './topics';
import { tryLocalCommand } from './localApi';
import type { CommandPayload, HeaterMode, ProfileId } from '../types/wire';

/** Builders for the `command` topic — start/stop, profile, target temp, heater mode, alerts. */
export function createCommandPublisher(client: DryerMqttClient, deviceId: string) {
  const topics = deviceTopics(deviceId);

  // Tries the local HTTP API first (same-network, low latency); only
  // publishes over MQTT if that didn't work — see localApi.ts for why
  // that path fails silently rather than surfacing its own errors.
  async function send(payload: CommandPayload): Promise<void> {
    const sentLocally = await tryLocalCommand(payload);
    if (!sentLocally) {
      client.publish(topics.command, payload);
    }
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
