// Firmware round-trips inactive options as zero or -1. A zero pressure or
// retention threshold is meaningful and should still be editable.
export function phaseOptionKeys(values, added = []) {
  const keys = [
    'targetOutflow',
    'outflowBelow',
    'pressureBelow',
    'minRetentionMl',
    'maxRetentionMl',
    'minimumDuration',
    'holdDuration',
    'debounceMs',
    'fallbackDuration',
  ];
  return keys.filter(key => {
    const off = ['pressureBelow', 'minRetentionMl', 'maxRetentionMl'].includes(key) ? -1 : 0;
    return added.includes(key) || (values[key] !== undefined && values[key] !== off);
  });
}

export function removePhaseOption(values, key) {
  const next = { ...values };
  delete next[key];
  return Object.keys(next).length ? next : undefined;
}
