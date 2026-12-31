import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';
import test from 'node:test';
import {
  START_BLOCK,
  isOwnProcess,
  processInFrame,
  startBlock,
} from '../src/utils/machineProcess.js';
import { CALIBRATION_PROFILE } from '../src/components/PumpFlowCalibration/profile.js';

// The kitchen-scale profiles' module parses coefficients with pumpFlowCalibration.js, whose Lingui macro is Vite-only.
registerHooks({
  resolve(specifier, context, next) {
    if (specifier === '@lingui/core/macro') {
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
const { runProfile, setupProfile } = await import('../src/utils/kitchenScaleCalibration.js');

const state = (connected, process) => ({ connected, status: { process } });

test('a run starts only while connected and no process is reported active', () => {
  assert.equal(startBlock(state(true, null)), null);
  assert.equal(startBlock(state(true, { a: 0, l: 'Finished' })), null);
  assert.equal(startBlock(state(true, { a: 1, l: 'Preinfusion' })), START_BLOCK.BUSY);
  assert.equal(startBlock(state(true, { a: 1 })), START_BLOCK.BUSY, 'steam reports no phase');
  assert.equal(startBlock(state(false, null)), START_BLOCK.DISCONNECTED);
  assert.equal(
    startBlock(state(false, { a: 1 })),
    START_BLOCK.DISCONNECTED,
    'with the socket down the last report is not trusted',
  );
  assert.equal(startBlock(undefined), START_BLOCK.DISCONNECTED);
});

test('a run waits for another run', () => {
  assert.equal(startBlock(state(true, null), true), START_BLOCK.RUN_IN_PROGRESS);
  assert.equal(startBlock(state(false, null), true), START_BLOCK.DISCONNECTED);
});

test('Steam mode and a machine that is not ready have their own reasons', () => {
  const status = extra => ({ connected: true, status: { process: null, ...extra } });
  assert.equal(startBlock(status({ mode: 2, process: { a: 1 } })), START_BLOCK.STEAM);
  assert.equal(startBlock(status({ mode: 2 })), START_BLOCK.STEAM);
  assert.equal(startBlock(status({ mode: 1, system: { state: 'ready' } })), null);
  assert.equal(startBlock(status({ mode: 0, system: null })), null, 'not reported yet');
  for (const state of ['error', 'updating', 'autotuning', 'waiting']) {
    assert.equal(startBlock(status({ mode: 0, system: { state } })), START_BLOCK.NOT_READY, state);
  }
});

test("a process is the tool's own only while active in one of its profile's phases", () => {
  for (const profile of [setupProfile(9), runProfile(1, 30), CALIBRATION_PROFILE]) {
    for (const phase of profile.phases) {
      assert.ok(isOwnProcess({ a: 1, l: phase.name }, profile), phase.name);
      assert.ok(!isOwnProcess({ a: 0, l: phase.name }, profile), `${phase.name} ended`);
    }
    assert.ok(!isOwnProcess({ a: 1, l: 'Brew' }, profile));
    assert.ok(!isOwnProcess({ a: 1 }, profile), 'a steam or water process has no phase name');
    assert.ok(!isOwnProcess(null, profile));
  }
  assert.ok(
    !isOwnProcess({ a: 1, l: setupProfile(1).phases[0].name }, setupProfile(9)),
    'a run at another pressure is not this one',
  );
});

test('a frame says own, other, idle, or nothing about the process', () => {
  const profile = runProfile(9, 60);
  const hold = profile.phases[1].name;
  assert.equal(processInFrame({ tp: 'evt:status', m: 1 }, profile), null);
  assert.equal(processInFrame({ process: null }, profile), 'idle');
  assert.equal(processInFrame({ process: { a: 0, l: 'Finished' } }, profile), 'idle');
  assert.equal(processInFrame({ process: { a: 1, l: hold } }, profile), 'own');
  assert.equal(processInFrame({ process: { a: 1, l: 'Infusion' } }, profile), 'other');
  assert.equal(processInFrame({ process: { a: 1, s: 'grind', l: 'Grinding' } }, profile), 'other');
});
