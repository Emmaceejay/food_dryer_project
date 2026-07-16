import type { DryerMqttClient } from './client';
import { deviceTopics } from './topics';
import type { CommandPayload, ConfigPayload, CustomProfilePayload, ProfileId } from '../types/wire';

/** Builders for the two outbound topics — `command` (no auth) and `config` (auth-token gated). */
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
    setFan1Auto: () => send({ fan1_mode: 'auto' }),
    setFan1Manual: (speedPct: number) => send({ fan1_mode: 'manual', fan1_speed_pct: speedPct }),
    forceHeaterOff: () => send({ heater_override: 'force_off' }),
    setHeaterAuto: () => send({ heater_override: 'auto' }),

    /** Requires `authToken` to be set — caller must check this before offering these actions. */
    setBroker: (
      authToken: string,
      broker: Pick<ConfigPayload, 'mqtt_host' | 'mqtt_port' | 'mqtt_use_tls' | 'mqtt_user' | 'mqtt_pass'>,
    ) => client.publish(topics.config, { auth_token: authToken, ...broker } satisfies ConfigPayload),

    pushCustomProfile: (authToken: string, profile: CustomProfilePayload) =>
      client.publish(topics.config, { auth_token: authToken, custom_profile: profile } satisfies ConfigPayload),
  };
}

export type CommandPublisher = ReturnType<typeof createCommandPublisher>;
