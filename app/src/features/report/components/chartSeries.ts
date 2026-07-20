import type { ChartSeries } from './TelemetryChart';
import { CHART_SERIES_1, CHART_SERIES_2 } from '../../../lib/palette';

// Shared between RunDetail (a real run's data) and EmptyRunDetail (the
// always-visible empty-state placeholder) so both render identical chart
// shells — series names/colors/axes never differ just because there's no
// data yet.

export const TEMP_SERIES: ChartSeries[] = [
  { key: 'tempInlet', label: 'Inlet', unit: '°C', color: CHART_SERIES_1, getValue: (r) => r.tempInlet },
  { key: 'tempChamber', label: 'Chamber', unit: '°C', color: CHART_SERIES_2, getValue: (r) => r.tempChamber },
];

export const MOISTURE_SERIES: ChartSeries[] = [
  { key: 'humidityInlet', label: 'Inlet', unit: '%', color: CHART_SERIES_1, getValue: (r) => r.humidityInlet },
  { key: 'humidityChamber', label: 'Chamber', unit: '%', color: CHART_SERIES_2, getValue: (r) => r.humidityChamber },
];

export const DUTY_SERIES: ChartSeries[] = [
  { key: 'heater1DutyPct', label: 'Power-saver duty', unit: '%', color: CHART_SERIES_1, getValue: (r) => r.heater1DutyPct },
  { key: 'heater2DutyPct', label: 'Boost duty', unit: '%', color: CHART_SERIES_2, getValue: (r) => r.heater2DutyPct },
];
