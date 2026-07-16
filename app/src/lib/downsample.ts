/**
 * Bucket-averages a numeric series by time so charts never render tens of
 * thousands of raw points for a multi-day run. Non-numeric (null) samples in
 * a bucket are ignored when averaging; a bucket with no numeric samples
 * yields null.
 */
export function downsampleByTime<T extends { ts: number }>(
  rows: T[],
  bucketMs: number,
  pick: (row: T) => number | null,
): { ts: number; value: number | null }[] {
  if (rows.length === 0) return [];

  const buckets = new Map<number, number[]>();
  for (const row of rows) {
    const bucketKey = Math.floor(row.ts / bucketMs) * bucketMs;
    const value = pick(row);
    if (value === null) continue;
    const list = buckets.get(bucketKey);
    if (list) list.push(value);
    else buckets.set(bucketKey, [value]);
  }

  return Array.from(buckets.entries())
    .sort(([a], [b]) => a - b)
    .map(([ts, values]) => ({
      ts,
      value: values.length ? values.reduce((sum, v) => sum + v, 0) / values.length : null,
    }));
}

/** Picks a bucket size so a run of the given duration renders at most ~target points. */
export function pickBucketMs(spanMs: number, targetPoints = 300): number {
  const raw = spanMs / targetPoints;
  const oneMinute = 60_000;
  return Math.max(oneMinute, Math.round(raw / oneMinute) * oneMinute);
}
