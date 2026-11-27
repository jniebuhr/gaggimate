import assert from 'node:assert/strict';
import test from 'node:test';
import { grindAvailable, grindTabAvailable, grindWeightEnabled } from '../src/utils/grind.js';

test('grind tab needs a relay, the smart-grind plug or a grinder that weighs on its own', () => {
  assert.equal(grindAvailable({ altRelayFunction: 0 }, { dualBoiler: false }), false);
  assert.equal(grindTabAvailable({ altRelayFunction: 0 }, { dualBoiler: false }, false), false);
  assert.equal(grindTabAvailable({ altRelayFunction: 0 }, { dualBoiler: false }, true), true);
  assert.equal(grindTabAvailable({ altRelayFunction: 1 }, { dualBoiler: false }, false), true);
  assert.equal(grindTabAvailable({ smartGrindActive: true }, { dualBoiler: true }, false), true);
});

test('a grinder alone does not make the grind-delay setting relevant', () => {
  assert.equal(grindAvailable({ altRelayFunction: 0 }, { dualBoiler: false }), false);
});

test('weight is enabled only when available and selected (firmware forces it without a relay)', () => {
  assert.equal(grindWeightEnabled(true, 1), true);
  assert.equal(grindWeightEnabled(true, 0), false);
  assert.equal(grindWeightEnabled(false, 1), false);
  assert.equal(grindWeightEnabled(undefined, 1), false);
});
