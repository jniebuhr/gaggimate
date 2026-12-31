import test from 'node:test';
import assert from 'node:assert/strict';
import { shotToProfiles } from '../src/pages/ShotHistory/shotToProfile.js';

// Samples every 250 ms along [time, pressure, flow] points, with an idle start and a little finger wobble
function makeShot(points, volume = null) {
  const samples = [];
  for (let i = 0; i * 0.25 <= points.at(-1)[0]; i++) {
    const time = i * 0.25;
    const next = Math.max(
      1,
      points.findIndex(p => p[0] >= time),
    );
    const [a, b] = [points[next - 1], points[next]];
    const alpha = (time - a[0]) / (b[0] - a[0]);
    const wobble = [0, 0.1, 0, -0.1][i % 4];
    const at = k => {
      const value = a[k] + (b[k] - a[k]) * alpha;
      return value > 0 ? value + wobble : 0;
    };
    samples.push({ t: time * 1000, tt: 93, tp: at(1), tf: at(2), cp: at(1) });
  }
  return { id: '7', volume, samples };
}

const shotToProfile = shot => {
  const result = shotToProfiles(shot);
  return result && result.profiles[result.suggested];
};

const summary = profile =>
  profile.phases.map(p => [p.name, p.duration, p.pump?.target ?? p.pump, p.transition.type]);

test('holds, ramps and declines become one phase each', () => {
  const profile = shotToProfile(
    makeShot(
      [
        [0, 0, 0],
        [2, 0, 0],
        [2.01, 3, 4],
        [10, 3, 4],
        [13, 9, 4],
        [22, 9, 4],
        [37, 5, 4],
      ],
      36,
    ),
  );
  assert.deepEqual(summary(profile), [
    ['Preinfusion', 8, 'pressure', 'instant'],
    ['Hold', 12, 'pressure', 'linear'],
    ['Decline', 30, 'pressure', 'linear'], // 15 s plus the time to reach the weight
  ]);
  assert.deepEqual(profile.phases[2].targets, [{ type: 'volumetric', operator: 'gte', value: 36 }]);
  assert.equal(profile.temperature, 93);
});

test('each level of detail adds a phase', () => {
  const { profiles } = shotToProfiles(
    makeShot([
      [0, 3, 4],
      [8, 3, 4],
      [11, 9, 4],
      [20, 9, 4],
      [30, 5, 4],
      [36, 7, 2],
      [45, 2, 2],
    ]),
  );
  assert.deepEqual(
    profiles.map(p => p.phases.length),
    profiles.map((_, i) => i + 1),
  );
  assert.ok(profiles.length <= 12);
});

test('a pause switches the pump off and a flow-only shot keeps a flow target', () => {
  const profile = shotToProfile(
    makeShot([
      [0, 0, 4],
      [6, 0, 4],
      [6.01, 0, 0],
      [14, 0, 0],
      [14.01, 0, 2],
      [30, 0, 2],
    ]),
  );
  assert.deepEqual(summary(profile), [
    ['Hold', 6, 'flow', 'instant'],
    ['Pause', 8, 0, 'instant'],
    ['Hold', 16, 'flow', 'instant'],
  ]);
});

test('a short finger slip is ignored', () => {
  const shot = makeShot([
    [0, 9, 4],
    [20, 9, 4],
  ]);
  for (const i of [40, 41, 44]) Object.assign(shot.samples[i], { tp: 0, tf: 8 });
  assert.equal(shotToProfile(shot).phases.length, 1);
});

test('a shot without targets gives no profile', () => {
  assert.equal(
    shotToProfile(
      makeShot([
        [0, 0, 0],
        [5, 0, 0],
      ]),
    ),
    null,
  );
});
