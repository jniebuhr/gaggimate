import assert from 'node:assert/strict';
import test from 'node:test';
import {
  withAutotunePid,
  withEdit,
  withoutUneditedPid,
} from '../src/pages/Settings/settingsForm.js';

test('autotuned gains replace the old ones in a loaded form and keep unsaved edits', () => {
  const form = { pid: '58.397,1.027,249.055', kf: '0', pidEdited: true, targetSteamTemp: '150' };
  assert.deepEqual(withAutotunePid(form, '30.056,0.334,138.830,0.735'), {
    pid: '30.056,0.334,138.830',
    kf: '0.735',
    pidEdited: false,
    targetSteamTemp: '150',
  });
});

test('a form that has not loaded, or a result without gains, is left as it is', () => {
  const empty = {};
  assert.equal(withAutotunePid(empty, '30.056,0.334,138.830,0.735'), empty);
  const form = { pid: '58.397,1.027,249.055', kf: '0' };
  assert.equal(withAutotunePid(form, undefined), form);
});

const loaded = { pid: '58.397,1.027,249.055', kf: '0', targetSteamTemp: '150' };

test('gains the user did not set are left out of a save', () => {
  assert.deepEqual(withoutUneditedPid(loaded), { targetSteamTemp: '150' });
  const other = withEdit(loaded, { targetSteamTemp: '140' });
  assert.deepEqual(withoutUneditedPid(other), { targetSteamTemp: '140' });
});

test('gains the user set are saved, even when they equal the ones shown', () => {
  assert.deepEqual(withoutUneditedPid(withEdit(loaded, { kf: '0.5' })), { ...loaded, kf: '0.5' });
  assert.deepEqual(withoutUneditedPid(withEdit(loaded, { pid: loaded.pid })), loaded);
});
