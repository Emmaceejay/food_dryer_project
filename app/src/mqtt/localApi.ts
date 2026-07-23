// Local-network fallback for commands — talks directly to the device's
// HTTP API (see firmware HttpApiManager) instead of round-tripping
// through the MQTT broker, when both are on the same network. Falls
// back to nothing on any failure; the caller is responsible for then
// publishing over MQTT instead (see commands.ts).
//
// Deliberately silent/best-effort: this is a speed optimization, not a
// separate feature with its own error states. A browser blocking the
// request as mixed content (HTTPS page, HTTP device) looks identical
// here to the device simply being unreachable — both just mean "use
// MQTT instead," which is exactly what happens either way.
import type { CommandPayload } from '../types/wire';
import { AUTH_TOKEN } from '../config/env';

const LOCAL_TIMEOUT_MS = 500;

let lastKnownLocalIp: string | undefined;

/** Called by DeviceContext whenever a fresh `announce` message arrives. */
export function setLocalIp(ip: string | undefined): void {
  lastKnownLocalIp = ip;
}

/**
 * Attempts to send a command directly to the device's local HTTP API.
 * Resolves true if the device accepted it, false on absolutely any
 * failure (unreachable, wrong network, mixed-content block, timeout,
 * bad auth token) — never throws.
 */
export async function tryLocalCommand(payload: CommandPayload): Promise<boolean> {
  if (!lastKnownLocalIp || !AUTH_TOKEN) return false;

  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), LOCAL_TIMEOUT_MS);
  try {
    const res = await fetch(`http://${lastKnownLocalIp}/api/command`, {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'X-Auth-Token': AUTH_TOKEN,
      },
      body: JSON.stringify(payload),
      signal: controller.signal,
    });
    return res.ok;
  } catch {
    return false;
  } finally {
    clearTimeout(timer);
  }
}
