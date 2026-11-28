import assert from 'node:assert/strict';
import test from 'node:test';
import {
  grindAvailable,
  grindNoticeText,
  grindTabAvailable,
  grindWeightEnabled,
} from '../src/utils/grind.js';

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

test('grind notice text is the firmware string as plain text, or empty', () => {
  assert.equal(grindNoticeText('GBW is in a menu'), 'GBW is in a menu');
  assert.equal(grindNoticeText('  GBW busy, try again  '), 'GBW busy, try again');
  assert.equal(grindNoticeText(''), '');
  assert.equal(grindNoticeText('   '), '');
  assert.equal(grindNoticeText(null), '');
  assert.equal(grindNoticeText(undefined), '');
  assert.equal(grindNoticeText(0), '');
  assert.equal(grindNoticeText(42), '');
  assert.equal(grindNoticeText(true), '');
  assert.equal(grindNoticeText({ text: 'GBW busy' }), '');
  assert.equal(grindNoticeText(['GBW busy']), '');
});

test('grind notice text is capped at 60 characters', () => {
  const long = 'x'.repeat(500);
  assert.equal(grindNoticeText(long).length, 60);
  assert.equal(grindNoticeText(`  ${long}  `).length, 60);
});

test('grind notice text leaves markup characters untouched (React renders them as text)', () => {
  assert.equal(grindNoticeText('<img src=x onerror=alert(1)>'), '<img src=x onerror=alert(1)>');
  assert.equal(grindNoticeText(`a & b "c" 'd'`), `a & b "c" 'd'`);
});
