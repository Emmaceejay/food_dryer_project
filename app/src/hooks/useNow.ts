import { useEffect, useState } from 'react';

/** Re-renders the caller once per second — used for live elapsed/remaining timers
 *  that need to keep ticking between telemetry updates (~30s cadence). */
export function useNow(intervalMs = 1000): number {
  const [now, setNow] = useState(() => Date.now());

  useEffect(() => {
    const id = setInterval(() => setNow(Date.now()), intervalMs);
    return () => clearInterval(id);
  }, [intervalMs]);

  return now;
}
