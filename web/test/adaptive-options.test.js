import test from 'node:test';
import assert from 'node:assert/strict';
import { phaseOptionKeys, removePhaseOption } from '../src/pages/ProfileEdit/adaptiveOptions.js';

test('phase settings skip firmware sentinels and retain meaningful zero thresholds', () => {
  const values = {
    targetOutflow: 0,
    outflowBelow: 0,
    pressureBelow: 0,
    minRetentionMl: -1,
    maxRetentionMl: 0,
    minimumDuration: 0,
    holdDuration: 0,
    debounceMs: 0,
    fallbackDuration: 0,
  };
  assert.deepEqual(phaseOptionKeys(values), ['pressureBelow', 'maxRetentionMl']);
  assert.deepEqual(phaseOptionKeys(values, ['minimumDuration']), [
    'pressureBelow',
    'maxRetentionMl',
    'minimumDuration',
  ]);
});

test('removing a phase option preserves other fields without mutating the phase', () => {
  const values = { targetOutflow: 1.2, pressureBelow: 0 };
  const next = removePhaseOption(values, 'targetOutflow');
  assert.deepEqual(next, { pressureBelow: 0 });
  assert.equal(values.targetOutflow, 1.2);
  assert.equal(removePhaseOption(next, 'pressureBelow'), undefined);
});

test('invalid imported values remain visible for correction', () => {
  assert.deepEqual(phaseOptionKeys({ targetOutflow: -1, pressureBelow: -2, minRetentionMl: -1 }), [
    'targetOutflow',
    'pressureBelow',
  ]);
});
