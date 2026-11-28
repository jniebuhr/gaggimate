// Client-side validation for the firmware-advertised Live Brew capability.
// No defaults are invented: controls stay unavailable until the firmware supplies limits.
export function liveBrewLimitsAreValid(limits) {
  return (
    Number.isFinite(limits?.minPressure) &&
    Number.isFinite(limits?.maxPressure) &&
    Number.isFinite(limits?.minFlow) &&
    Number.isFinite(limits?.maxFlow) &&
    limits.minPressure >= 0 &&
    limits.maxPressure > limits.minPressure &&
    limits.minFlow >= 0 &&
    limits.maxFlow > limits.minFlow
  );
}

export function clampLiveBrewSetpoint(value, min, max) {
  if (!Number.isFinite(value) || !Number.isFinite(min) || !Number.isFinite(max) || max < min)
    return null;
  return Math.min(max, Math.max(min, value));
}

// Convert a vertical control position (0 = bottom, 1 = top) to pressure.
export function pressureFromVerticalPosition(position, min, max) {
  const clampedPosition = clampLiveBrewSetpoint(position, 0, 1);
  if (clampedPosition === null) return null;
  const value = min + clampedPosition * (max - min);
  return clampLiveBrewSetpoint(Math.round(value * 10) / 10, min, max);
}

export function liveBrewPressureRequest({ active, pressure, limits }) {
  const nextPressure = clampLiveBrewSetpoint(pressure, limits?.minPressure, limits?.maxPressure);
  if (nextPressure === null) return null;
  return active
    ? { tp: 'req:live-brew:set-pressure', pressure: nextPressure }
    : { tp: 'req:live-brew:start', pressure: nextPressure, flow: limits.minFlow };
}
export function liveBrewStartIsSafe({ connected, systemReady, available, limits }) {
  return !!connected && !!systemReady && !!available && liveBrewLimitsAreValid(limits);
}
