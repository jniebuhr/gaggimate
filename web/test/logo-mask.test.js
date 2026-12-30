import assert from 'node:assert/strict';
import test from 'node:test';
import {
  decodeLogo,
  detectBackground,
  encodeLogo,
  pixelsToMask,
  visibleBounds,
} from '../src/utils/logoMask.js';

const pixels = (...rgba) => new Uint8ClampedArray(rgba.flat());
const BLACK = [0, 0, 0, 255];
const WHITE = [255, 255, 255, 255];
const CLEAR = [0, 0, 0, 0];

test('detectBackground reads the corners of opaque images only', () => {
  assert.equal(detectBackground(pixels(CLEAR, WHITE, CLEAR), 3, 1), null);
  assert.equal(Math.round(detectBackground(pixels(WHITE, BLACK, WHITE), 3, 1)), 255);
  assert.equal(detectBackground(pixels(BLACK, WHITE, BLACK), 3, 1), 0);
});

test('pixelsToMask keeps the logo and drops the background, inverted on request', () => {
  for (const [image, background] of [
    [pixels(CLEAR, WHITE, CLEAR), null],
    [pixels(WHITE, BLACK, WHITE), 255],
    [pixels(BLACK, WHITE, BLACK), 0],
  ]) {
    assert.deepEqual([...pixelsToMask(image, background)], [0, 255, 0]);
    assert.deepEqual([...pixelsToMask(image, background, true)], [255, 0, 255]);
  }
});

test('pixelsToMask removes backgrounds that are not pure white or black', () => {
  const lightGray = [224, 224, 224, 255];
  const darkGray = [40, 40, 40, 255];
  for (const image of [pixels(lightGray, BLACK, lightGray), pixels(darkGray, WHITE, darkGray)]) {
    const mask = pixelsToMask(image, detectBackground(image, 3, 1));
    assert.deepEqual([...mask], [0, 255, 0]);
    assert.deepEqual(visibleBounds(mask, 3, 1), { x: 1, y: 0, width: 1, height: 1 });
  }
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
