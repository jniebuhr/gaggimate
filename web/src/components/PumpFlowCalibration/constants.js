// Feature-scoped constants for the calibration state machine and I/O timing.
// Kept in the feature folder because none of these are meaningful elsewhere.

export const PHASE = Object.freeze({
  IDLE: 'idle',
  RUNNING: 'running',
  ANALYZING: 'analyzing',
  DONE: 'done',
  ERROR: 'error',
});

export const MODE_STANDBY = 0;
export const MODE_BREW = 1;
export const SHOT_END_TIMEOUT_MS = 5 * 60 * 1000;
export const POST_MODE_SETTLE_MS = 1500;
// The machine reports a new mode or profile within 500 ms; this leaves room for a slow link.
export const START_STATE_TIMEOUT_MS = 3000;
// A started process is reported within 500 ms.
export const START_TIMEOUT_MS = 10000;
// Extended recording (scale settling) delays the index entry by up to ~3 s after the pump stops.
export const SHOT_SAVED_POLL_RETRIES = 15;
export const SHOT_SAVED_POLL_DELAY_MS = 1000;
export const SLOG_FETCH_RETRIES = 20;
export const SLOG_FETCH_DELAY_MS = 1000;
