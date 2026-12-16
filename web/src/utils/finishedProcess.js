// Classifies the controller's process status (`process.s`) so a finished grind is not shown as a brew.
export function processKind(p) {
  if (p?.s === 'grind') return 'grind';
  if (p?.s === 'brew') return 'brew';
  return null;
}

const MAX_ELAPSED_MS = 3600000;

// Display values of a finished grind: elapsed time, ground weight (volumetric only) and the target.
// Anything missing or implausible (a wrapped elapsed counter, a zero weight) is left out.
export function finishedGrindSummary(p) {
  const e = Number(p?.e);
  const pp = Number(p?.pp);
  const pt = Number(p?.pt);
  const volumetric = p?.tt === 'volumetric';
  const timed = p?.tt === 'time';
  let target = null;
  if (pt > 0 && Number.isFinite(pt)) {
    if (volumetric) target = { unit: 'g', value: pt };
    else if (timed) target = { unit: 's', value: pt / 1000 };
  }
  return {
    elapsedMs: Number.isFinite(e) && e > 0 && e <= MAX_ELAPSED_MS ? e : null,
    weight: volumetric && Number.isFinite(pp) && pp > 0 ? pp : null,
    target,
  };
}
