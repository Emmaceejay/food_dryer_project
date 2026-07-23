import type { DryerMqttClient } from './client';
import { deviceTopics } from './topics';
import { tryLocalCommand } from './localApi';
import type { CommandPayload, HeaterMode, ProfileId } from '../types/wire';

/**
 * Builders for the `command` topic — start/stop, profile, target temp,
 * heater mode, alerts. Reads the client's auto-detected device id at
 * send time (not fixed at creation), so whichever board is actually
 * running gets the command, even if it changed since the app loaded.
 */
export function createCommandPublisher(client: DryerMqttClient) {
  // Tries the local HTTP API first (same-network, low latency); only
  // publishes over MQTT if that didn't work — see localApi.ts for why
  // that path fails silently rather than surfacing its own errors.
  async function send(payload: CommandPayload): Promise<void> {
    const deviceId = client.getDeviceId();
    if (!deviceId) {
      console.warn('[commands] no device detected yet — command dropped', payload);
      return;
    }

    const sentLocally = await tryLocalCommand(payload);
    if (!sentLocally) {
      client.publish(deviceTopics(deviceId).command, payload);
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
