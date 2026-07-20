import { useMemo } from 'react';
import {
  CartesianGrid,
  Legend,
  Line,
  LineChart,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts';
import type { TelemetryRow } from '../../../db/schema';
import { downsampleByTime, pickBucketMs } from '../../../lib/downsample';
import styles from './TelemetryChart.module.css';

export interface ChartSeries {
  key: string;
  label: string;
  color: string;
  unit: string;
  getValue: (row: TelemetryRow) => number | null;
}

interface TelemetryChartProps {
  title: string;
  rows: TelemetryRow[];
  series: ChartSeries[];
  emptyHint?: string;
}

export function TelemetryChart({
  title,
  rows,
  series,
  emptyHint = 'No telemetry recorded for this run yet.',
}: TelemetryChartProps) {
  const data = useMemo(() => {
    if (rows.length === 0) return [];
    const spanMs = rows[rows.length - 1].ts - rows[0].ts;
    const bucketMs = pickBucketMs(Math.max(spanMs, 60_000));

    const bySeries = series.map((s) => downsampleByTime(rows, bucketMs, s.getValue));
    const timestamps = new Set<number>();
    bySeries.forEach((points) => points.forEach((p) => timestamps.add(p.ts)));

    return Array.from(timestamps)
      .sort((a, b) => a - b)
      .map((ts) => {
        const point: Record<string, number | null | string> = {
          ts,
          time: new Date(ts).toLocaleTimeString(undefined, { hour: '2-digit', minute: '2-digit' }),
        };
        series.forEach((s, i) => {
          const match = bySeries[i].find((p) => p.ts === ts);
          point[s.key] = match?.value ?? null;
        });
        return point;
      });
  }, [rows, series]);

  if (rows.length === 0) {
    return (
      <div className={styles.empty}>
        <p>{title}</p>
        <p className={styles.hint}>{emptyHint}</p>
      </div>
    );
  }

  return (
    <div className={styles.wrap}>
      <h3 className={styles.title}>{title}</h3>
      <ResponsiveContainer width="100%" height={220}>
        <LineChart data={data} margin={{ top: 4, right: 12, left: 0, bottom: 0 }}>
          <CartesianGrid strokeDasharray="3 3" stroke="var(--border)" />
          <XAxis dataKey="time" tick={{ fontSize: 11, fill: 'var(--ink-faint)' }} minTickGap={32} />
          <YAxis tick={{ fontSize: 11, fill: 'var(--ink-faint)' }} width={40} />
          <Tooltip
            contentStyle={{
              background: 'var(--surface-2)',
              border: '1px solid var(--border)',
              borderRadius: 8,
              fontSize: 12,
            }}
          />
          <Legend wrapperStyle={{ fontSize: 12 }} />
          {series.map((s) => (
            <Line
              key={s.key}
              type="monotone"
              dataKey={s.key}
              name={`${s.label} (${s.unit})`}
              stroke={s.color}
              dot={false}
              connectNulls
              strokeWidth={2}
            />
          ))}
        </LineChart>
      </ResponsiveContainer>
    </div>
  );
}
