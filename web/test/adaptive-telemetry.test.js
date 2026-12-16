import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const source = readFileSync(
  new URL('../src/pages/ShotAnalyzer/components/shotChart/model/chartSeries.js', import.meta.url),
  'utf8',
);
const body = source
  .slice(source.indexOf('function getSampleValue'))
  .replaceAll('export function ', 'function ');
const toNumberOrNull = value => {
  const number = Number(value);
  return Number.isFinite(number) ? number : null;
};
const safeMax = (values, fallback) => (values.length ? Math.max(...values) : fallback);
const safeMin = (values, fallback) => (values.length ? Math.min(...values) : fallback);
const getSpikeResistantSeriesMax = (points, { fallback }) =>
  points.length ? Math.max(...points.map(point => point.y)) : fallback;
const createPumpedWaterSource = samples => ({
  usesRecordedPumpedWater:
    samples.length > 0 && samples.every(sample => Number.isFinite(Number(sample.wp))),
});
const { buildSeries, buildAxisRanges } = new Function(
  'TARGET_FLOW_MAX',
  'TARGET_PRESSURE_MAX',
  'toNumberOrNull',
  'safeMax',
  'safeMin',
  'getSpikeResistantSeriesMax',
  'createPumpedWaterSource',
  'getPuckResistanceValue',
  'getLiquidResistanceValue',
  `${body}; return { buildSeries, buildAxisRanges };`,
)(
  20,
  20,
  toNumberOrNull,
  safeMax,
  safeMin,
  getSpikeResistantSeriesMax,
  createPumpedWaterSource,
  () => null,
  () => null,
);

test('hidden estimates do not stretch the weight axis', () => {
  const series = buildSeries(
    Array.from({ length: 12 }, (_, i) => ({ t: i * 200, w: i, wp: i * 9 })),
  );
  series.retention = series.weight.map(p => ({ x: p.x, y: 90 }));
  assert.ok(series.weight.length > 0);
  const ordinary = buildAxisRanges(series, { weight: true });
  const withRetention = buildAxisRanges(series, { weight: true, retention: true });
  assert.ok(ordinary.weightAxisMax < 20);
  assert.ok(withRetention.weightAxisMax >= 90);
});

test('adaptive chart telemetry derives outflow, retention, guard, and capped prediction from recorded samples', () => {
  const samples = [
    { t: 0, v: 0, wp: 0, fl: 4, tf: 2, vf: 3 },
    { t: 1000, v: 1, wp: 4, fl: 4, tf: 2, vf: 3 },
    { t: 2000, v: 2, wp: 8, fl: 4, tf: 2, vf: 3 },
  ];
  const series = buildSeries(samples, {
    tailSeconds: 20,
    pauseRetentionMl: 3,
    resumeRetentionMl: 1,
  });
  assert.equal(series.actualOutflow.length, 3);
  assert.ok(series.actualOutflow[2].y > 0 && series.actualOutflow[2].y <= 1);
  assert.equal(series.retention[1].y, 3);
  assert.equal(series.retentionGuard.length, 2);
  assert.ok(series.predictedEndWeight[2].y <= 5);
});

test('legacy samples remain renderable without a pumped counter or adaptive profile', () => {
  const series = buildSeries([
    { t: 0, v: 0, fl: 2 },
    { t: 1000, v: 1, fl: 2 },
  ]);
  assert.equal(series.retention.length, 2);
  assert.equal(series.predictedEndWeight[1].y, 1);
  assert.equal(series.retentionGuard.length, 0);
});

test('profile dose defaults are not persisted as actual per-shot dose or ratio', async () => {
  const { hydrateLoadedShotNotes } = await import(
    '../src/pages/ShotAnalyzer/services/shotDoseNotes.js'
  );
  const namedDefaultShot = { profile: '18g Classic', volume: 36 };
  const unknown = hydrateLoadedShotNotes({
    loaded: { doseIn: '', doseOut: '', ratio: '' },
    currentShot: namedDefaultShot,
  });
  assert.equal(unknown.nextNotes.doseIn, '');
  assert.equal(unknown.nextNotes.ratio, '');
  const recorded = hydrateLoadedShotNotes({
    loaded: { doseIn: '16', doseOut: '32', ratio: '' },
    currentShot: namedDefaultShot,
  });
  assert.equal(recorded.nextNotes.doseIn, '16');
  assert.equal(recorded.nextNotes.ratio, '2.00');
});

test('chart does not count a reconnect jump or tare as drainage and caps tail mass', () => {
  const series = buildSeries(
    [
      { t: 0, v: 0, wp: 0 },
      { t: 500, v: 10, wp: 15 },
      { t: 1000, v: 0, wp: 15 },
      { t: 3000, v: 5, wp: 15 },
      { t: 3500, v: 6, wp: 15 },
    ],
    { tailSeconds: 3, staleSampleMs: 1500 },
  );
  assert.deepEqual(
    series.retention.map(p => p.y),
    [0, 5, 5, 5, 4],
  );
  assert.equal(series.predictedEndWeight[1].y, 18);
});

test('keep an existing saved ratio if the shot has incomplete dose metadata', async () => {
  const { hydrateLoadedShotNotes } = await import(
    '../src/pages/ShotAnalyzer/services/shotDoseNotes.js'
  );
  assert.equal(
    hydrateLoadedShotNotes({ loaded: { ratio: '2.20' }, currentShot: { volume: 33 } }).nextNotes
      .ratio,
    '2.20',
  );
});
