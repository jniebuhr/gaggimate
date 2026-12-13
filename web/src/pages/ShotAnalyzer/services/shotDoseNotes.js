export function calculateRatio(doseIn, doseOut) {
  if (doseIn && doseOut && Number.parseFloat(doseIn) > 0 && Number.parseFloat(doseOut) > 0) {
    return (Number.parseFloat(doseOut) / Number.parseFloat(doseIn)).toFixed(2);
  }
  return '';
}

export function hydrateLoadedShotNotes({ loaded, currentShot }) {
  const nextNotes = { ...loaded };
  let autoSave = false;

  // A profile dose is a recipe default, not evidence of the dose used in this shot.
  if (!nextNotes.doseOut && currentShot.volume) {
    nextNotes.doseOut = currentShot.volume.toFixed(1);
    autoSave = true;
  }

  if (nextNotes.doseIn && nextNotes.doseOut) {
    nextNotes.ratio = calculateRatio(nextNotes.doseIn, nextNotes.doseOut);
  } else if (!nextNotes.ratio) {
    nextNotes.ratio = '';
  }

  return { nextNotes, autoSave };
}
