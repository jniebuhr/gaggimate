import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { validProgram, adaptiveError, finalYield } from '../src/pages/ProfileEdit/brewProgram.js';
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

const timed = () => load('../../docs/adaptive-brew/adaptive-timed-yield.json');

test('disabled profiles accept the inactive firmware limit values', () => {
  const p = timed();
  const settings = { enabled: false, maxShotSeconds: 0, staleSampleMs: 0, pausePumpedMl: 0 };
  assert.equal(adaptiveError(settings, p.phases, p.dose), '');
  assert.ok(adaptiveError({ ...settings, enabled: true }, p.phases, p.dose));
});

test('timed yield uses the last weight or dose-adjusted ratio and permits tighter programs', () => {
  const p = timed();
  const last = p.phases.at(-1);
  const error = () => adaptiveError(p.adaptive, p.phases, p.dose);
  assert.equal(error(), '');
  assert.equal(finalYield(p.phases, p.dose), 36);
  last.targets = [{ type: 'ratio', operator: 'gte', value: 2 }];
  p.dose = 19;
  last.program = { flow: ['min', 'targetWeight', 'targetShotSeconds'] };
  assert.equal(finalYield(p.phases, p.dose), 38);
  assert.equal(error(), '');
  assert.ok(validate(p), JSON.stringify(validate.errors));
  p.dose = 0;
  assert.match(error(), /dose/);
  for (const targets of [
    [],
    [{ type: 'volumetric', value: 36, operator: 'lte' }],
    [...last.targets, ...last.targets],
  ]) {
    last.targets = targets;
    assert.match(error(), /weight/);
  }
  p.adaptive.targetShotSeconds = 0;
  assert.equal(error(), '');
});

test('timed yield rejects competing controls and invalid times', () => {
  const p = timed();
  const error = () => adaptiveError(p.adaptive, p.phases, p.dose);
  for (const seconds of [-1, '30', null, NaN, 45, 46]) {
    p.adaptive.targetShotSeconds = seconds;
    assert.match(error(), /shot time/);
  }
  p.adaptive.targetShotSeconds = 30;
  p.phases[1].adaptive = { fallbackDuration: 20 };
  assert.match(error(), /phase time/);
  delete p.phases[1].adaptive;
  p.adaptive.mode = 'drain';
  assert.match(error(), /Track/);
  assert.equal(validate(p), false);
  p.adaptive.mode = 'track';
  p.phases[1].adaptive = { targetOutflow: 1 };
  assert.match(error(), /Phase 2/);
  assert.equal(validate(p), false);
  p.adaptive.enabled = false;
  assert.equal(error(), '');
});

test('hidden limits and other phases cannot bypass save validation', () => {
  const p = timed();
  const error = () => adaptiveError(p.adaptive, p.phases, p.dose);
  p.adaptive.maxShotSeconds = 601;
  assert.match(error(), /Shot time limit/);
  p.adaptive.maxShotSeconds = 45;
  p.phases[0].adaptive = { debounceMs: 0.5 };
  assert.match(error(), /Phase 1.*Debounce/);
  p.phases[0].adaptive = { pressureBelow: -1, minRetentionMl: 0 };
  assert.equal(error(), '');
});
