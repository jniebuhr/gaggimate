import assert from 'node:assert/strict';
import test from 'node:test';
import { clampLiveBrewSetpoint, liveBrewLimitsAreValid, liveBrewPressureRequest, liveBrewStartIsSafe, pressureFromVerticalPosition } from '../src/utils/liveBrew.js';

test('Live Brew requires firmware-advertised finite limits', () => {
  assert.equal(liveBrewLimitsAreValid({ minPressure: 0, maxPressure: 16, minFlow: 0, maxFlow: 10 }), true);
  assert.equal(liveBrewLimitsAreValid({ minPressure: 0, maxPressure: 16 }), false);
  assert.equal(liveBrewLimitsAreValid({ minPressure: 0, maxPressure: 0, minFlow: 0, maxFlow: 10 }), false);
});

test('Live Brew setpoints clamp to advertised limits and reject invalid values', () => {
  assert.equal(clampLiveBrewSetpoint(-1, 0, 16), 0);
  assert.equal(clampLiveBrewSetpoint(20, 0, 16), 16);
  assert.equal(clampLiveBrewSetpoint(9.5, 0, 16), 9.5);
  assert.equal(clampLiveBrewSetpoint(Number.NaN, 0, 16), null);
});

test('vertical pressure control maps bottom to minimum and top to maximum', () => {
  assert.equal(pressureFromVerticalPosition(0, 0, 16), 0);
  assert.equal(pressureFromVerticalPosition(0.5, 0, 16), 8);
  assert.equal(pressureFromVerticalPosition(1, 0, 16), 16);
  assert.equal(pressureFromVerticalPosition(-1, 0, 16), 0);
  assert.equal(pressureFromVerticalPosition(2, 0, 16), 16);
  assert.equal(pressureFromVerticalPosition(Number.NaN, 0, 16), null);
});
test('setup pressure gesture starts the shot, while later gestures only change pressure', () => {
  const limits = { minPressure: 0, maxPressure: 16, minFlow: 0, maxFlow: 10 };
  assert.deepEqual(liveBrewPressureRequest({ active: false, pressure: 2, limits }), {
    tp: 'req:live-brew:start', pressure: 2, flow: 0,
  });
  assert.deepEqual(liveBrewPressureRequest({ active: true, pressure: 9, limits }), {
    tp: 'req:live-brew:set-pressure', pressure: 9,
  });
  assert.equal(liveBrewPressureRequest({ active: false, pressure: Number.NaN, limits }), null);
});
test('Live Brew start is gated by connection, readiness, capability, and limits', () => {
  const limits = { minPressure: 0, maxPressure: 16, minFlow: 0, maxFlow: 10 };
  assert.equal(liveBrewStartIsSafe({ connected: true, systemReady: true, available: true, limits }), true);
  assert.equal(liveBrewStartIsSafe({ connected: false, systemReady: true, available: true, limits }), false);
  assert.equal(liveBrewStartIsSafe({ connected: true, systemReady: false, available: true, limits }), false);
  assert.equal(liveBrewStartIsSafe({ connected: true, systemReady: true, available: false, limits }), false);
});
