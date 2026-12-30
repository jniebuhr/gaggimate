import { t } from '@lingui/core/macro';
import {
  decodeLogo,
  detectBackground,
  encodeLogo,
  LOGO_MAX_HEIGHT,
  LOGO_MAX_WIDTH,
  pixelsToMask,
  visibleBounds,
} from './logoMask.js';

const LOGO_URL = '/api/standby-logo';
const WORK_SIZE = 1600; // longest side used while looking for the logo in the source image

function drawScaled(bitmap, source, width, height) {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext('2d');
  ctx.imageSmoothingQuality = 'high';
  ctx.drawImage(bitmap, source.x, source.y, source.width, source.height, 0, 0, width, height);
  return ctx.getImageData(0, 0, width, height).data;
}

const fit = (width, height, maxWidth, maxHeight) => {
  const scale = Math.min(1, maxWidth / width, maxHeight / height);
  return [Math.max(1, Math.round(width * scale)), Math.max(1, Math.round(height * scale))];
};

// Trims the empty border and scales the rest down to the space on the standby screen; small logos keep their size.
export async function imageToLogo(blob, inverted = false) {
  const bitmap = await createImageBitmap(blob).catch(() => {
    throw new Error(t`Could not read this image.`);
  });
  try {
    const full = { x: 0, y: 0, width: bitmap.width, height: bitmap.height };
    const [w, h] = fit(full.width, full.height, WORK_SIZE, WORK_SIZE);
    const px = drawScaled(bitmap, full, w, h);
    const background = detectBackground(px, w, h);
    const bounds = visibleBounds(pixelsToMask(px, background, inverted), w, h);
    if (!bounds) throw new Error(t`This image is empty.`);
    const sx = full.width / w;
    const sy = full.height / h;
    const crop = {
      x: bounds.x * sx,
      y: bounds.y * sy,
      width: bounds.width * sx,
      height: bounds.height * sy,
    };
    const [width, height] = fit(crop.width, crop.height, LOGO_MAX_WIDTH, LOGO_MAX_HEIGHT);
    return {
      mask: pixelsToMask(drawScaled(bitmap, crop, width, height), background, inverted),
      width,
      height,
    };
  } finally {
    bitmap.close();
  }
}

export function logoToDataUrl({ mask, width, height }, [r, g, b]) {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext('2d');
  const image = ctx.createImageData(width, height);
  mask.forEach((alpha, p) => image.data.set([r, g, b, alpha], p * 4));
  ctx.putImageData(image, 0, 0);
  return canvas.toDataURL();
}

// Returns null when no custom logo is set.
export async function fetchStandbyLogo() {
  const response = await fetch(LOGO_URL, { cache: 'no-store' });
  if (response.status === 404) return null;
  if (!response.ok) throw new Error(`HTTP ${response.status}`);
  return decodeLogo(await response.arrayBuffer());
}

export async function uploadStandbyLogo(logo) {
  const response = await fetch(LOGO_URL, {
    method: 'POST',
    headers: { 'Content-Type': 'application/octet-stream' },
    // A File, because the app's native HTTP bridge carries binary only for File bodies.
    body: new File([encodeLogo(logo)], 'logo.bin', { type: 'application/octet-stream' }),
  });
  if (!response.ok) throw new Error((await response.text()) || t`Upload failed`);
}

export async function deleteStandbyLogo() {
  const response = await fetch(LOGO_URL, { method: 'DELETE' });
  if (!response.ok) throw new Error((await response.text()) || t`Could not remove image`);
}
