import assert from 'node:assert/strict';
import test from 'node:test';
import {
  decodeLogo,
  detectMode,
  encodeLogo,
  invertMode,
  pixelsToMask,
  visibleBounds,
} from '../src/utils/logoMask.js';

const pixels = (...rgba) => new Uint8ClampedArray(rgba.flat());
const BLACK = [0, 0, 0, 255];
const WHITE = [255, 255, 255, 255];
const CLEAR = [0, 0, 0, 0];

test('detectMode uses transparency first, then the background in the corners', () => {
  assert.equal(detectMode(pixels(CLEAR, WHITE, CLEAR), 3, 1), 'alpha');
  assert.equal(detectMode(pixels(WHITE, BLACK, WHITE), 3, 1), 'dark');
  assert.equal(detectMode(pixels(BLACK, WHITE, BLACK), 3, 1), 'light');
});

test('pixelsToMask keeps the logo and drops the background, inverted on request', () => {
  const darkOnLight = pixels(WHITE, BLACK, WHITE);
  assert.deepEqual([...pixelsToMask(darkOnLight, 'dark')], [0, 255, 0]);
  assert.deepEqual([...pixelsToMask(darkOnLight, invertMode('dark'))], [255, 0, 255]);
  const transparent = pixels(CLEAR, WHITE, CLEAR);
  assert.deepEqual([...pixelsToMask(transparent, 'alpha')], [0, 255, 0]);
  assert.deepEqual([...pixelsToMask(transparent, invertMode('alpha'))], [255, 0, 255]);
});

test('visibleBounds trims the empty border', () => {
  const mask = new Uint8Array(5 * 4);
  mask[1 * 5 + 2] = 255;
  mask[2 * 5 + 3] = 255;
  assert.deepEqual(visibleBounds(mask, 5, 4), { x: 2, y: 1, width: 2, height: 2 });
  assert.equal(visibleBounds(new Uint8Array(20), 5, 4), null);
});

test('encodeLogo writes the LVGL header and decodeLogo reads it back', () => {
  const logo = { mask: Uint8Array.from([0, 64, 128, 255, 1, 2]), width: 3, height: 2 };
  const buffer = encodeLogo(logo);
  assert.equal(new DataView(buffer).getUint32(0, true), 14 | (3 << 10) | (2 << 21));
  assert.deepEqual(decodeLogo(buffer), logo);
  assert.equal(decodeLogo(buffer.slice(0, 8)), null);
});
