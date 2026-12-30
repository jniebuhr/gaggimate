import assert from 'node:assert/strict';
import test from 'node:test';
import {
  buildSubmitFormData,
  changedFields,
  savedFormState,
  withAutotunePid,
  withEditedKey,
  withLaterEdits,
  withoutGainKeys,
  withSchedules,
} from '../src/pages/Settings/settingsForm.js';

const loaded = {
  pid: '58.397,1.027,249.055',
  kf: '0',
  targetSteamTemp: 150,
  brewDelay: 1200,
  homekit: true,
  button0: '0',
  button1: '1',
  button2: '0',
  buttonBehavior: '0,1,0',
  autowakeupSchedules: '07:00|1111111',
  deviceIp: '192.0.2.1',
};

const save = (form, { from = loaded, applied = new Set(), restart = false } = {}) =>
  Object.fromEntries(buildSubmitFormData(changedFields(form, from, applied), restart));

test('a save sends only the field that changed', () => {
  assert.deepEqual(save({ ...loaded, targetSteamTemp: '140' }), { targetSteamTemp: '140' });
});

test('a value typed back to the loaded one is not sent', () => {
  assert.deepEqual(save({ ...loaded, targetSteamTemp: '150' }), {});
});

test('a checkbox turned off is sent as off', () => {
  assert.deepEqual(save({ ...loaded, homekit: false }), { homekit: '0' });
});

test('a restart is sent without unchanged fields', () => {
  assert.deepEqual(save(loaded, { restart: true }), { restart: '1' });
});

test('imported or profile fields are sent even when they equal the loaded ones', () => {
  assert.deepEqual(save(loaded, { applied: new Set(['brewDelay', 'homekit']) }), {
    brewDelay: '1200',
    homekit: '1',
  });
});

test('gains the user typed are sent even when they equal the shown ones', () => {
  const applied = withEditedKey(new Set(), 'pid');
  assert.deepEqual(save(loaded, { applied }), { pid: '58.397,1.027,249.055,0', kf: '0' });
  const other = new Set();
  assert.equal(withEditedKey(other, 'targetSteamTemp'), other);
});

test('an autotune result drops gains typed before it from the next save', () => {
  const applied = withoutGainKeys(new Set(['pid', 'kf', 'targetSteamTemp']));
  assert.deepEqual([...applied], ['targetSteamTemp']);
  assert.deepEqual(save(loaded, { applied }), { targetSteamTemp: '150' });
  const none = new Set(['brewDelay']);
  assert.equal(withoutGainKeys(none), none);
});

test('a changed part of a combined setting sends the whole setting', () => {
  assert.deepEqual(save({ ...loaded, kf: '0.5' }), {
    pid: '58.397,1.027,249.055,0.5',
    kf: '0.5',
  });
  assert.deepEqual(save({ ...loaded, button1: '0' }), {
    button0: '0',
    button1: '0',
    button2: '0',
    buttonBehavior: '0,0,0',
  });
});

test('fields that limit each other are sent together', () => {
  const from = {
    emptyTankDistance: 200,
    fullTankDistance: 100,
    systemLedBrightness: 200,
    systemLedMinBrightness: 100,
    baristaLedBrightness: 180,
    baristaLedMinBrightness: 80,
  };
  assert.deepEqual(save({ ...from, fullTankDistance: '90' }, { from }), {
    emptyTankDistance: '200',
    fullTankDistance: '90',
  });
  assert.deepEqual(save({ ...from, systemLedMinBrightness: '90' }, { from }), {
    systemLedBrightness: '200',
    systemLedMinBrightness: '90',
  });
  assert.deepEqual(save({ ...from, baristaLedBrightness: '170' }, { from }), {
    baristaLedBrightness: '170',
    baristaLedMinBrightness: '80',
  });
});

test('after a save the standby display toggle follows the stored brightness', () => {
  assert.equal(savedFormState({ standbyBrightness: 40 }).form.standbyDisplayEnabled, true);
  assert.equal(savedFormState({ standbyBrightness: 0 }).form.standbyDisplayEnabled, false);
});

test('fields edited while a save is out are kept and sent by the next save', () => {
  const submitted = { ...loaded, targetSteamTemp: '140' };
  const current = { ...submitted, brewDelay: '1500' };
  const response = { ...loaded, targetSteamTemp: 140, homekit: false };
  const form = withLaterEdits(response, submitted, current, new Set());
  assert.equal(form.homekit, false);
  assert.deepEqual(save(form, { from: response }), { brewDelay: '1500' });
});

test('a key applied while a save is out keeps its value, also when it equals the submitted one', () => {
  const response = { ...loaded, brewDelay: 900 };
  assert.equal(withLaterEdits(response, loaded, loaded, new Set(['brewDelay'])).brewDelay, 1200);
});

test('gains an autotune changed while a save is out are not taken for edits', () => {
  const current = withAutotunePid(loaded, '30.056,0.334,138.830,0.735');
  const response = { ...loaded, pid: '31,0.3,139', kf: '0.7' };
  assert.equal(withLaterEdits(response, loaded, current, new Set()).pid, '31,0.3,139');
  const typed = withLaterEdits(response, loaded, current, new Set(['pid']));
  assert.equal(typed.pid, '30.056,0.334,138.830');
});

test('a standby brightness edited while a save is out keeps its toggle', () => {
  const submitted = { ...loaded, standbyDisplayEnabled: true, standbyBrightness: 8 };
  const { form: response } = savedFormState({ ...loaded, standbyBrightness: 0 });
  const current = { ...submitted, standbyBrightness: '12' };
  const form = withLaterEdits(response, submitted, current, new Set());
  assert.equal(form.standbyDisplayEnabled, true);
  assert.equal(save(form, { from: response }).standbyBrightness, '12');
  const unedited = withLaterEdits(response, submitted, submitted, new Set());
  assert.equal(unedited.standbyDisplayEnabled, false);
});

test('a save keeps the dashboard layout, which is stored in the browser', t => {
  const storage = { getItem: key => (key === 'dashboardLayout' ? 'order-last' : null) };
  globalThis.window = { localStorage: storage };
  globalThis.localStorage = storage;
  t.after(() => {
    delete globalThis.window;
    delete globalThis.localStorage;
  });
  const { form, loaded: after } = savedFormState({ standbyBrightness: 0 });
  assert.equal(form.dashboardLayout, 'order-last');
  assert.equal(after.dashboardLayout, 'order-last');
});

test('turning the standby display off sends brightness 0', () => {
  const from = { ...loaded, standbyDisplayEnabled: true, standbyBrightness: 40 };
  assert.deepEqual(save({ ...from, standbyDisplayEnabled: false }, { from }), {
    standbyDisplayEnabled: 'false',
    standbyBrightness: '0',
  });
});

test('a profile field the machine does not support is not sent', () => {
  assert.deepEqual(
    save({ ...loaded, steamPid: undefined }, { applied: new Set(['steamPid']) }),
    {},
  );
});

test('a second save does not send back schedules another client changed', () => {
  // The page loaded 07:00; another client stored 06:30 before this page saved its steam temperature.
  const response = {
    pid: '58.397,1.027,249.055,0',
    targetSteamTemp: 140,
    brewDelay: 1200,
    homekit: true,
    buttonBehavior: '0,1,0',
    standbyBrightness: 0,
    autowakeupSchedules: '06:30|1111100',
  };
  const { form, schedules, loaded: after } = savedFormState(response);
  assert.deepEqual(
    save(withSchedules({ ...form, brewDelay: '1500' }, schedules), { from: after }),
    {
      brewDelay: '1500',
    },
  );
});

test('changed wake-up schedules are sent', () => {
  assert.deepEqual(save({ ...loaded, autowakeupSchedules: '06:30|1111100' }), {
    autowakeupSchedules: '06:30|1111100',
  });
});

test('autotuned gains are shown and not sent back unless edited', () => {
  const pid = '30.056,0.334,138.830,0.735';
  const form = withAutotunePid({ ...loaded, targetSteamTemp: '140' }, pid);
  assert.equal(form.pid, '30.056,0.334,138.830');
  assert.equal(form.kf, '0.735');
  assert.equal(form.targetSteamTemp, '140');

  const fresh = withAutotunePid(loaded, pid);
  assert.deepEqual(save(form, { from: fresh }), { targetSteamTemp: '140' });
  assert.equal(save({ ...form, kf: '0.8' }, { from: fresh }).pid, '30.056,0.334,138.830,0.8');
});

test('a form that has not loaded, or a result without gains, is left as it is', () => {
  const empty = {};
  assert.equal(withAutotunePid(empty, '30.056,0.334,138.830,0.735'), empty);
  assert.equal(withAutotunePid(loaded, undefined), loaded);
});
