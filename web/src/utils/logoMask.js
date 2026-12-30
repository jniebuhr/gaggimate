// The standby logo lives on the device as a 4-byte LVGL header (8-bit alpha) + one alpha byte per pixel.
// The display tints it with the text color of its theme, so only the shape is kept.
export const LOGO_MAX_WIDTH = 400;
export const LOGO_MAX_HEIGHT = 200;

const COLOR_FORMAT_ALPHA_8BIT = 14;
const HEADER_BYTES = 4;
const VISIBLE = 16; // alpha below this counts as empty when trimming

const luminance = (px, i) => 0.299 * px[i] + 0.587 * px[i + 1] + 0.114 * px[i + 2];

// Brightness of an opaque image's background, taken from its corners. Images with transparency have none: null.
export function detectBackground(px, width, height) {
  for (let i = 3; i < px.length; i += 4) {
    if (px[i] < 250) return null;
  }
  const corners = [0, width - 1, (height - 1) * width, height * width - 1];
  return corners.reduce((sum, p) => sum + luminance(px, p * 4), 0) / corners.length;
}

// The shape is the image's transparency if it has any, otherwise its contrast with the background: anything darker
// than a light background, or lighter than a dark one.
export function pixelsToMask(px, background, inverted = false) {
  const range = background > 127 ? -background : 255 - background;
  const mask = new Uint8Array(px.length / 4);
  for (let i = 0, p = 0; i < px.length; i += 4, p++) {
    const alpha =
      background === null
        ? px[i + 3]
        : Math.round(255 * Math.min(1, Math.max(0, (luminance(px, i) - background) / range)));
    mask[p] = inverted ? 255 - alpha : alpha;
  }
  return mask;
}

// Smallest box around everything visible, or null for an empty image.
export function visibleBounds(mask, width, height) {
  let left = width;
  let top = height;
  let right = -1;
  let bottom = -1;
  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) {
      if (mask[y * width + x] < VISIBLE) continue;
      left = Math.min(left, x);
      right = Math.max(right, x);
      top = Math.min(top, y);
      bottom = y;
    }
  }
  return right < 0 ? null : { x: left, y: top, width: right - left + 1, height: bottom - top + 1 };
}

export function encodeLogo({ mask, width, height }) {
  const out = new Uint8Array(HEADER_BYTES + mask.length);
  const header = (COLOR_FORMAT_ALPHA_8BIT | (width << 10) | (height << 21)) >>> 0;
  new DataView(out.buffer).setUint32(0, header, true);
  out.set(mask, HEADER_BYTES);
  return out.buffer;
}

export function decodeLogo(buffer) {
  if (buffer.byteLength < HEADER_BYTES) return null;
  const header = new DataView(buffer).getUint32(0, true);
  const width = (header >>> 10) & 0x7ff;
  const height = header >>> 21;
  const mask = new Uint8Array(buffer, HEADER_BYTES);
  return width > 0 && mask.length === width * height ? { mask, width, height } : null;
}
