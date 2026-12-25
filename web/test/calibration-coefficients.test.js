// Both pump calibrations (their hooks) compute the new pump model from the one the machine holds when a run starts. The
// Settings form's field is not used: it can hold an unsaved edit or an older value.
import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test, { beforeEach } from 'node:test';

// The hooks run in plain Node: Preact's hooks are replaced by the few lines of render() below, and the run sequence,
// tested in calibration-run.test.js, by globalThis.testShot.
const stubs = {
  'preact/hooks': [
    'export const useCallback = fn => fn;',
    'export const useContext = () => ({ on() {}, off() {}, request: async () => ({}) });',
    'export const useEffect = () => {};',
    'export const useRef = initial => globalThis.testSlot(() => ({ current: initial }))[0];',
    'export const useState = initial => globalThis.testSlot(initial);',
  ].join('\n'),
  '@lingui/core/macro':
    'export const t = (strings, ...values) => String.raw({ raw: strings }, ...values);',
  'ApiService.js': [
    'export const ApiServiceContext = null;',
    "export const machine = { value: { connected: true, status: { selectedProfileId: 'daily' } } };",
    'export const updateSettingsCache = () => {};',
  ].join('\n'),
  'calibrationRun.js': [
    'export const leftToOtherText = () => "";',
    'export const startBlockText = () => null;',
    'export const startCalibrationShot = (api, { profile, record, prepare }) => ({',
    '  stop() {},',
    '  done: prepare().then(() => ({ stopped: false, shot: record ? globalThis.testShot(profile) : null })),',
    '});',
  ].join('\n'),
};
registerHooks({
  resolve(specifier, context, next) {
    const name = Object.hasOwn(stubs, specifier) ? specifier : specifier.split('/').at(-1);
    if (Object.hasOwn(stubs, name) && context.parentURL?.includes('/web/src/')) {
      return {
        url: `data:text/javascript,${encodeURIComponent(stubs[name])}`,
        shortCircuit: true,
      };
    }
    return next(specifier, context);
  },
});

const { usePumpFlowCalibration } = await import(
  '../src/components/PumpFlowCalibration/usePumpFlowCalibration.js'
);
const { STEP, useKitchenScaleCalibration } = await import(
  '../src/components/PumpFlowCalibration/useKitchenScaleCalibration.js'
);

// Calls the hook again with its kept state on every read, like a component that renders after each change.
function render(hook) {
  const slots = [];
  return () => {
    let index = 0;
    globalThis.testSlot = initial => {
      const i = index++;
      if (!(i in slots)) slots[i] = typeof initial === 'function' ? initial() : initial;
      const set = next => (slots[i] = typeof next === 'function' ? next(slots[i]) : next);
      return [slots[i], set];
    };
    return hook();
  };
}

let machineCoeffs;
beforeEach(() => {
  machineCoeffs = '10.000,5.000';
  globalThis.fetch = async url => {
    assert.equal(url, '/api/settings');
    return { ok: true, json: async () => ({ pumpModelCoeffs: machineCoeffs }) };
  };
});

// 10 s per pressure at an estimated 2 ml/s, of which the scale weighed 1.1 times and 0.9 times as much.
function bluetoothShot() {
  const samples = [];
  for (const [tp, factor] of [
    [1, 1.1],
    [9, 0.9],
  ]) {
    for (let s = 0; s <= 10; s++) {
      samples.push({ tt: 25, tp, t: (tp * 20 + s) * 1000, fl: 2, v: 2 * factor * s });
    }
  }
  return { version: 8, samples };
}

test('the Bluetooth-scale calibration starts from the pump model read when the run starts', async () => {
  const hook = render(() => usePumpFlowCalibration({}));
  globalThis.testShot = () => {
    machineCoeffs = '1.000,1.000'; // changed later: not what this run was measured with
    return bluetoothShot();
  };
  await hook().start();
  const { phase, results } = hook();
  assert.equal(phase, 'done');
  assert.equal(results.fromCoeffs, '10.000,5.000');
  assert.equal(results.newCoeffs, '11.000,4.500');
});

test('the Bluetooth-scale calibration refuses a pump model that is not numeric before the run', async () => {
  machineCoeffs = '';
  globalThis.testShot = () => assert.fail('no run');
  const hook = render(() => usePumpFlowCalibration({}));
  await hook().start();
  assert.equal(hook().phase, 'error');
  assert.match(hook().logs.at(-1).msg, /not numeric/);
});

test('the Bluetooth-scale calibration refuses a polynomial model before the run', async () => {
  machineCoeffs = '1,2,3,4';
  globalThis.testShot = () => assert.fail('no run');
  const hook = render(() => usePumpFlowCalibration({}));
  await hook().start();
  assert.equal(hook().phase, 'error');
  assert.match(hook().logs.at(-1).msg, /"1,2,3,4" are a polynomial model/);
});

// A run of the kitchen-scale wizard: the hold at a steady 2 ml/s for the profile's time.
function kitchenShot(profile) {
  const phase = profile.phases.at(-1);
  const samples = [];
  for (let t = 0; t <= phase.duration * 1000; t += 250) {
    samples.push({ t, phaseName: phase.name, cp: phase.pump.pressure, fl: 2 });
  }
  return { samples };
}

async function measure(hook, kind, factor) {
  await hook().start();
  hook().setGrams(kind, String(hook().run[kind].pumped * factor));
  hook().next();
}

async function measurePressure(hook, factor) {
  hook().back(); // the set-up needs live readings, which the stub does not send
  await measure(hook, STEP.SHORT, factor);
  await measure(hook, STEP.LONG, factor);
}

test('the kitchen-scale calibration starts from the pump model each pressure was measured with', async () => {
  globalThis.testShot = kitchenShot;
  const hook = render(() => useKitchenScaleCalibration({}));
  hook().begin();
  await measurePressure(hook, 1.1);
  assert.equal(hook().error, null);
  machineCoeffs = '1.000,1.000';
  await measurePressure(hook, 1.1);
  assert.equal(hook().step, STEP.SUMMARY);
  assert.deepEqual(hook().changes, [
    { pressure: 1, from: 10, to: 11 },
    { pressure: 9, from: 1, to: 1.1 },
  ]);
});

test('the kitchen-scale calibration refuses two runs measured with different pump models', async () => {
  globalThis.testShot = kitchenShot;
  const hook = render(() => useKitchenScaleCalibration({}));
  hook().begin();
  hook().back();
  await measure(hook, STEP.SHORT, 1.1);
  machineCoeffs = '1.000,1.000';
  await measure(hook, STEP.LONG, 1.1);
  assert.match(hook().error, /The pump model on the machine changed between the two runs/);
  assert.equal(hook().step, STEP.LONG);
  assert.deepEqual(hook().changes, []);
});

test('the kitchen-scale calibration refuses a polynomial model at its first run', async () => {
  machineCoeffs = '1,2,3,4';
  const hook = render(() => useKitchenScaleCalibration({}));
  hook().begin();
  await hook().start();
  assert.match(hook().error, /polynomial model/);
  assert.equal(hook().step, STEP.SETUP);
});
