import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { validProgram, adaptiveError } from '../src/pages/ProfileEdit/brewProgram.js';
import Ajv from 'ajv';

const load = path => JSON.parse(readFileSync(new URL(path, import.meta.url), 'utf8'));
const validate = new Ajv().compile(load('../../schema/profile.json'));
const gravity = () => load('../../docs/adaptive-brew/adaptive-bloom-gravity.json');

test('both example strategies pass schema and editor validation', () => {
  for (const profile of [gravity(), load('../../docs/adaptive-brew/adaptive-bloom-flow.json')]) {
    assert.ok(validate(profile), JSON.stringify(validate.errors));
    assert.equal(adaptiveError(profile.adaptive, profile.phases), '');
  }
});

test('reject ambiguous or malformed programs before saving', () => {
  for (const program of [
    { flow: ['+', 1] },
    { pressureLimit: 'unknown' },
    { temperature: false },
    { flow: ['if', 0, 1] },
    { power: 100 },
    { exitWhen: ['/', 1, 0] },
    null,
    {},
  ]) {
    const profile = gravity();
    profile.phases[1].program = program;
    assert.equal(validProgram(program), false);
    assert.equal(validate(profile), false);
  }
  const profile = gravity();
  profile.phases[3].adaptive.targetOutflow = 1;
  assert.equal(validate(profile), false);
  assert.match(adaptiveError(profile.adaptive, profile.phases), /Phase 4/);
  profile.adaptive.resumeRetentionMl = profile.adaptive.pauseRetentionMl;
  assert.match(adaptiveError(profile.adaptive, profile.phases), /retention/);
});

test('expressions have bounded depth and node count', () => {
  const tree = n => (n ? ['if', tree(n - 1), tree(n - 1), tree(n - 1)] : 1);
  assert.ok(validProgram({ flow: ['if', 'firstDrop', ['min', 'baseFlow', 'outflow'], 0.5] }));
  assert.equal(validProgram({ flow: tree(3) }), false);
  assert.equal(validProgram({ flow: ['+', 1, ['+', 1, ['+', 1, ['+', 1, ['+', 1, 0]]]]] }), false);
});
