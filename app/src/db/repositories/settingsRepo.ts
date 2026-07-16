import { db, type SettingsRow } from '../schema';
import type { ConnectionConfig } from '../../types/domain';

function toConnectionConfig(row: SettingsRow): ConnectionConfig {
  const { id: _id, ...cfg } = row;
  return cfg;
}

export async function loadConnectionConfig(): Promise<ConnectionConfig | undefined> {
  const row = await db.settings.get(1);
  return row ? toConnectionConfig(row) : undefined;
}

export async function saveConnectionConfig(cfg: ConnectionConfig): Promise<void> {
  await db.settings.put({ id: 1, ...cfg });
}

export async function clearConnectionConfig(): Promise<void> {
  await db.settings.delete(1);
}
