import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test from 'node:test';
import { parseBinaryShot } from '../src/pages/ShotHistory/parseBinaryShot.js';

// The coefficients are parsed by pumpFlowCalibration.js, whose Lingui macro is Vite-only; plain Node gets a stand-in.
registerHooks({
  resolve(specifier, context, next) {
    if (
      specifier === '@lingui/core/macro' &&
      context.parentURL?.endsWith('/pumpFlowCalibration.js')
    ) {
      return {
        url: `data:text/javascript,${encodeURIComponent(
          'export const t = (strings, ...values) => String.raw({ raw: strings }, ...values);',
        )}`,
        shortCircuit: true,
      };
    }
    return next(specifier, context);
  },
});

const {
  BUILD_MAX_S,
  checkWeight,
  computeFactor,
  flowChanges,
  holdPhaseName,
  measureRun,
  measuredCoefficients,
  newCoefficients,
  parseGrams,
  runProfile,
  setupProfile,
  setupWatch,
  summaryCoefficients,
  weightNote,
  withRunEntry,
} = await import('../src/utils/kitchenScaleCalibration.js');

// A run's shot log: a build of buildS seconds, then a hold of holdS seconds, one sample every 250 ms at a steady flow.
function samples({ pressure, buildS = 5, holdS, flow = 8, holdPressure = pressure, step = 250 }) {
  const out = [];
  const end = (buildS + holdS) * 1000;
  for (let t = 0; t <= end; t += step) {
    const holding = t >= buildS * 1000;
    out.push({
      t,
      phaseName: holding ? holdPhaseName(pressure) : `Build ${pressure} bar`,
      cp: holding ? holdPressure : (pressure * t) / (buildS * 1000),
      fl: flow,
    });
  }
  return out;
}

const codeOf = code => err => err.code === code;

// A v8 .slog as the machine writes it (shot_log_format.h): 512-byte header with the phase transitions, 30-byte samples
// with every field. Each sample is [t ms, pressure bar, pump flow ml/s, phase, extended recording].
function slog(samples, phaseNames) {
  const size = 30;
  const buffer = new ArrayBuffer(512 + samples.length * size);
  const view = new DataView(buffer);
  view.setUint32(0, 0x544f4853, true);
  view.setUint8(4, 8);
  view.setUint8(5, size);
  view.setUint16(6, 512, true);
  view.setUint16(8, 250, true);
  view.setUint32(12, 0x3fff, true);
  view.setUint32(16, samples.length, true);
  let transitions = 0;
  samples.forEach(([t, cp, fl, phase, extended], i) => {
    if (i === 0 || phase !== samples[i - 1][3]) {
      const base = 110 + transitions * 29;
      view.setUint16(base, i, true);
      view.setUint8(base + 2, phase);
      new TextEncoder().encodeInto(phaseNames[phase], new Uint8Array(buffer, base + 4, 24));
      transitions++;
    }
    const base = 512 + i * size;
    view.setUint32(base, t, true);
    view.setUint16(base + 4 + 6, Math.round(cp * 10), true);
    view.setInt16(base + 4 + 8, Math.round(fl * 100), true);
    view.setUint16(base + 4 + 22, extended ? 0x10 : 0, true);
  });
  view.setUint8(110 + 12 * 29, transitions);
  return buffer;
}

test('the run profile builds the pressure and then holds it for the time asked', () => {
  const profile = runProfile(9, 30);
  const [build, hold] = profile.phases;
  assert.deepEqual(build.targets, [{ type: 'pressure', operator: 'gte', value: 8.55 }]);
  assert.equal(build.pump.pressure, 9);
  assert.equal(build.duration, BUILD_MAX_S);
  assert.equal(hold.name, holdPhaseName(9));
  assert.equal(hold.duration, 30);
  assert.equal(hold.pump.pressure, 9);
  assert.ok(
    !profile.utility,
    'the run must be saved to the history, the analysis reads it from there',
  );
});

test('the set-up profile is a utility profile, so it is not saved as a shot', () => {
  const profile = setupProfile(1);
  assert.equal(profile.utility, true);
  assert.equal(profile.phases.length, 1);
  assert.equal(profile.phases[0].pump.pressure, 1);
});

test('a run reports the whole volume pumped, the hold time and its pressure', () => {
  const run = measureRun(samples({ pressure: 1, holdS: 10, flow: 8 }), 1, 10);
  // 15 s at 8 ml/s.
  assert.ok(Math.abs(run.pumped - 120) < 0.01, run.pumped);
  assert.equal(run.holdTime, 10);
  assert.equal(run.holdPressure, 1);
});

test('a log that starts late takes the water until then from the machine count', () => {
  const whole = samples({ pressure: 1, holdS: 30 });
  const late = whole.filter(s => s.t >= 4000).map(s => ({ ...s, wp: 8 * (s.t / 1000) }));
  assert.equal(measureRun(late, 1, 30).pumped, measureRun(whole, 1, 30).pumped);
  // The count of the run before does not get in.
  assert.equal(measureRun([{ ...whole[0], wp: 250 }, ...whole.slice(1)], 1, 30).pumped, 280);
});

test('a run without the hold phase, cut short or off the pressure is refused', () => {
  assert.throws(() => measureRun(samples({ pressure: 1, holdS: 10 }), 9, 10), codeOf('no-hold'));
  assert.throws(() => measureRun(samples({ pressure: 1, holdS: 5 }), 1, 10), codeOf('hold-short'));
  assert.throws(
    () => measureRun(samples({ pressure: 9, holdS: 10, holdPressure: 7.5 }), 9, 10),
    codeOf('pressure-off'),
  );
  // The margin is 0.3 bar at 1 bar and 10 % at 9 bar.
  assert.doesNotThrow(() =>
    measureRun(samples({ pressure: 1, holdS: 10, holdPressure: 1.25 }), 1, 10),
  );
  assert.doesNotThrow(() =>
    measureRun(samples({ pressure: 9, holdS: 10, holdPressure: 8.2 }), 9, 10),
  );
  assert.throws(
    () => measureRun(samples({ pressure: 1, holdS: 10, flow: 0 }), 1, 10),
    codeOf('no-flow'),
  );
});

test('the factor is the weighed difference over the pumped difference, so the build-up cancels', () => {
  // The model estimates 8 ml/s, the pump gives 9 g/s, and each run loses the same 7 g before and after.
  const short = { ...measureRun(samples({ pressure: 1, holdS: 10 }), 1, 10), grams: 15 * 9 - 7 };
  const long = { ...measureRun(samples({ pressure: 1, holdS: 30 }), 1, 30), grams: 35 * 9 - 7 };
  const result = computeFactor(1, short, long);
  assert.ok(Math.abs(result.factor - 9 / 8) < 1e-9, result.factor);
  assert.ok(Math.abs(result.actualFlow - 9) < 1e-9);
  assert.ok(Math.abs(result.estimatedFlow - 8) < 1e-9);
  assert.equal(result.time, 20);
});

test('weights that do not grow, or a factor outside 0.5 to 2, are refused', () => {
  const short = { pumped: 100, holdTime: 10, grams: 100 };
  assert.throws(
    () => computeFactor(1, short, { pumped: 300, holdTime: 30, grams: 90 }),
    codeOf('grams-not-more'),
  );
  assert.throws(
    () => computeFactor(1, short, { pumped: 100, holdTime: 30, grams: 300 }),
    codeOf('pumped-not-more'),
  );
  assert.throws(
    () => computeFactor(1, short, { pumped: 300, holdTime: 30, grams: 150 }),
    codeOf('factor-range'),
  );
  assert.throws(
    () => computeFactor(1, short, { pumped: 300, holdTime: 30, grams: 550 }),
    codeOf('factor-range'),
  );
});

test('grams take a decimal point or comma, and nothing else', () => {
  assert.equal(parseGrams('123.4'), 123.4);
  assert.equal(parseGrams(' 123,4 '), 123.4);
  assert.equal(parseGrams('0'), 0);
  for (const bad of ['', '  ', 'abc', '-3', '1,2,3', undefined]) {
    assert.ok(Number.isNaN(parseGrams(bad)), String(bad));
  }
});

test('only the pressures measured get a new coefficient', () => {
  assert.equal(newCoefficients('10.205,5.521', { 1: 1.2, 9: 0.9 }), '12.246,4.969');
  assert.equal(newCoefficients('10.205,5.521', { 9: 0.9 }), '10.205,4.969');
  assert.equal(newCoefficients(' 10.205 , 5.521 ', { 1: 1 }), '10.205,5.521');
});

test('a shot log read by the history parser gives the hold by its phase name, without the settling samples', () => {
  const rows = [];
  // 5 s build at 6 ml/s, 10 s hold at 9 bar and 4 ml/s, then 3 s of settling after the pump stopped.
  for (let t = 0; t < 5000; t += 250) rows.push([t, (9 * t) / 5000, 6, 0, false]);
  for (let t = 5000; t <= 15000; t += 250) rows.push([t, 9, 4, 1, false]);
  for (let t = 15250; t <= 18000; t += 250) rows.push([t, 0.2, 0, 1, true]);
  const shot = parseBinaryShot(slog(rows, ['Build 9 bar', holdPhaseName(9)]), 'test');
  const run = measureRun(shot.samples, 9, 10);
  assert.equal(run.holdTime, 10);
  assert.ok(Math.abs(run.holdPressure - 9) < 1e-9, run.holdPressure);
  // 19 build intervals at 6 ml/s, 1 + 40 hold intervals at 4 ml/s, a quarter second each.
  assert.ok(Math.abs(run.pumped - (19 * 6 + 41 * 4) * 0.25) < 1e-6, run.pumped);
});

test('the summary shows the flow at each pressure, before and new', () => {
  assert.deepEqual(flowChanges('10.205,5.521', '9.680,4.860'), [
    { pressure: 1, from: 10.205, to: 9.68 },
    { pressure: 9, from: 5.521, to: 4.86 },
  ]);
});

test('repeating a run forgets only that run of that pressure', () => {
  const grams = { 1: { short: '160', long: '330' }, 9: { short: '120' } };
  assert.deepEqual(withRunEntry(grams, 1, 'long', ''), {
    1: { short: '160', long: '' },
    9: { short: '120' },
  });
  assert.deepEqual(withRunEntry({}, 9, 'short', null), { 9: { short: null } });
  assert.deepEqual(grams[1], { short: '160', long: '330' }, 'the previous state is not changed');
});

test('once saved, the summary shows what was saved, not the factors applied twice', () => {
  const factors = { 1: 1.2, 9: 0.9 };
  const before = summaryCoefficients('10.205,5.521', factors, null);
  assert.deepEqual(before, { from: '10.205,5.521', to: '12.246,4.969' });
  // After the save the settings form holds the new value.
  assert.deepEqual(summaryCoefficients('12.246,4.969', factors, before), before);
  assert.deepEqual(summaryCoefficients('10.205,5.521', {}, null), {
    from: '10.205,5.521',
    to: null,
  });
  assert.deepEqual(summaryCoefficients('1,2,3,4', factors, null), { from: '1,2,3,4', to: null });
});

test('the new coefficients start from the pump model each pressure was measured with', () => {
  assert.equal(measuredCoefficients({}), null);
  assert.equal(measuredCoefficients({ 1: { coeffs: '10,5' }, 9: { coeffs: '10,5' } }), '10,5');
  assert.equal(measuredCoefficients({ 1: null, 9: { coeffs: '10,5' } }), '10,5');
  assert.equal(measuredCoefficients({ 1: { coeffs: '10,5' }, 9: { coeffs: '12,6' } }), '10,6');
});

test('two runs measured with different pump models give no factor', () => {
  const short = { grams: 100, pumped: 100, holdTime: 30, coeffs: '10,5' };
  const long = { grams: 200, pumped: 200, holdTime: 60, coeffs: '12,5' };
  assert.throws(() => computeFactor(1, short, long), codeOf('coeffs-changed'));
  assert.equal(computeFactor(1, short, { ...long, coeffs: '10,5' }).factor, 1);
});

// Feeds a set-up run one reading per 500 ms, as the machine reports them; returns the last answer and when it was steady.
function follow(watch, readings, from = 0) {
  let t = from;
  for (const [cp, fl] of readings) {
    const answer = watch.add({ t, cp, fl });
    if (answer.steady) return { ...answer, t };
    t += 500;
  }
  return { ...watch.add({ t, cp: readings.at(-1)[0], fl: readings.at(-1)[1] }), t };
}
const times = (n, reading) => Array.from({ length: n }, () => reading);

test('the set-up ends once the pressure and enough flow have held for 5 s', () => {
  const end = follow(setupWatch(1), [...times(4, [0.3, 5]), ...times(30, [1.0, 3.1])]);
  assert.deepEqual(end, { steady: true, advice: 'hold', t: 7000 });
});

test('the set-up asks for a wider valve below the flow limit, however long it holds', () => {
  for (const [pressure, flow] of [
    [1, 2.9],
    [9, 1.9],
  ]) {
    const end = follow(setupWatch(pressure), times(60, [pressure, flow]));
    assert.equal(end.steady, false);
    assert.equal(end.advice, 'open');
  }
  assert.equal(follow(setupWatch(9), times(60, [9, 2])).steady, true);
});

test('the set-up asks for a narrower valve when the pressure is not reached, but not while it builds', () => {
  const watch = setupWatch(9);
  assert.equal(watch.add({ t: 0, cp: 2, fl: 6 }).advice, 'wait');
  assert.equal(watch.add({ t: 9000, cp: 5, fl: 6 }).advice, 'close');
  assert.equal(watch.add({ t: 9500, cp: 11, fl: 3 }).advice, 'wait');
  assert.equal(watch.add({ t: 10000, cp: 11, fl: 0 }).advice, 'open');
});

test('a valve that still turns, or a dip in the pressure, starts the 5 s again', () => {
  const turning = Array.from({ length: 40 }, (_, i) => [1.0, 3 + i * 0.1]);
  assert.equal(follow(setupWatch(1), turning).steady, false);
  const end = follow(setupWatch(1), [...times(9, [1, 3]), [0.5, 3], ...times(30, [1, 3])]);
  assert.equal(end.t, 10 * 500 + 5000);
});

test('the set-up waits until a pressure that creeps up has arrived', () => {
  const creeping = Array.from({ length: 60 }, (_, i) => [Math.min(1, 0.8 + i * 0.01), 3.2]);
  const end = follow(setupWatch(1), creeping);
  assert.equal(end.steady, true);
  assert.ok(creeping[end.t / 500][0] >= 0.99);
  assert.equal(follow(setupWatch(1), times(60, [0.9, 3.2])).steady, false);
});

test('the set-up accepts a pressure that settles just below the target', () => {
  assert.equal(follow(setupWatch(1), times(60, [0.96, 3.2])).steady, true);
  assert.equal(follow(setupWatch(9), times(60, [8.6, 2.8])).steady, true);
});

test('a run takes whatever flow comes out', () => {
  assert.doesNotThrow(() => measureRun(samples({ pressure: 1, holdS: 30, flow: 1.7 }), 1, 30));
});

test('the note names the run, the weight and the pump model it was measured with', () => {
  assert.equal(
    weightNote(9, 60, 219.5, { pumped: 215.04, coeffs: '9.601,4.726' }),
    'Pump calibration: 9 bar, 60 s, 219.5 g weighed, 215.0 ml estimated, coefficients 9.601,4.726',
  );
});

test('a weight far from the estimate is refused right after its run', () => {
  checkWeight(119, 125);
  checkWeight(63, 125);
  for (const grams of [0, 11.9, 1190]) {
    assert.throws(() => checkWeight(grams, 125), { code: 'weight-off' });
  }
});
