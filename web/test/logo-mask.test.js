import assert from 'node:assert/strict';
import test from 'node:test';
import {
  decodeLogo,
  detectContrast,
  encodeLogo,
  pixelsToMask,
  visibleBounds,
} from '../src/utils/logoMask.js';

const pixels = (...rgba) => new Uint8ClampedArray(rgba.flat());
const BLACK = [0, 0, 0, 255];
const WHITE = [255, 255, 255, 255];
const CLEAR = [0, 0, 0, 0];

const opaque = (...rgb) => [...rgb, 255];

test('detectContrast compares opaque images with their border', () => {
  assert.equal(detectContrast(pixels(CLEAR, WHITE, CLEAR), 3, 1), null);
  const { background, range } = detectContrast(pixels(WHITE, BLACK, WHITE), 3, 1);
  assert.equal(Math.round(background), 255);
  assert.equal(Math.round(range), 255);
});

test('pixelsToMask keeps the logo and drops the background, inverted on request', () => {
  const lightGray = opaque(224, 224, 224);
  const darkGray = opaque(40, 40, 40);
  for (const image of [
    pixels(CLEAR, WHITE, CLEAR),
    pixels(WHITE, BLACK, WHITE),
    pixels(BLACK, WHITE, BLACK),
    pixels(lightGray, BLACK, lightGray),
    pixels(lightGray, WHITE, lightGray),
    pixels(darkGray, WHITE, darkGray),
    pixels(darkGray, BLACK, darkGray),
    pixels(WHITE, opaque(200, 30, 30), WHITE),
  ]) {
    const contrast = detectContrast(image, 3, 1);
    const mask = pixelsToMask(image, contrast);
    assert.deepEqual([...mask], [0, 255, 0]);
    assert.deepEqual([...pixelsToMask(image, contrast, true)], [255, 0, 255]);
    assert.deepEqual(visibleBounds(mask, 3, 1), { x: 1, y: 0, width: 1, height: 1 });
  }
});

test('a logo that touches the corners keeps its shape', () => {
  const W = WHITE;
  const B = BLACK;
  const diagonal = pixels(B, W, W, W, B, W, W, W, B);
  const contrast = detectContrast(diagonal, 3, 3);
  assert.deepEqual([...pixelsToMask(diagonal, contrast)], [255, 0, 0, 0, 255, 0, 0, 0, 255]);
  assert.deepEqual(
    [...pixelsToMask(diagonal, contrast, true)],
    [0, 255, 255, 255, 0, 255, 255, 255, 0],
  );
});

test('faint noise in a blank image does not become a logo', () => {
  const blank = pixels(WHITE, opaque(250, 250, 250), WHITE);
  assert.equal(visibleBounds(pixelsToMask(blank, detectContrast(blank, 3, 1)), 3, 1), null);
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
