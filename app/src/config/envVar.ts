/** Reads a Vite build-time env var, treating an empty string as unset. */
export function envString(key: string): string | undefined {
  const value = import.meta.env[key];
  return typeof value === 'string' && value.length > 0 ? value : undefined;
}
