import { effect, signal } from '@preact/signals';
import { t } from '@lingui/core/macro';
import { machine } from '../services/ApiService.js';
import { fetchAndParseShot, fetchShotIndex } from '../components/PumpFlowCalibration/api.js';
import { CALIBRATION_PROFILE_ID } from '../components/PumpFlowCalibration/profile.js';
import {
  MODE_BREW,
  MODE_STANDBY,
  POST_MODE_SETTLE_MS,
  SHOT_END_TIMEOUT_MS,
  SHOT_SAVED_POLL_DELAY_MS,
  SHOT_SAVED_POLL_RETRIES,
  START_STATE_TIMEOUT_MS,
  START_TIMEOUT_MS,
} from '../components/PumpFlowCalibration/constants.js';
import { RUN_PROFILE_ID, SETUP_PROFILE_ID } from './kitchenScaleCalibration.js';
import { START_BLOCK, processActive, processInFrame, startBlock } from './machineProcess.js';
import { WARNING_LEVEL, activeWarnings, parseWarningStates } from './warnings.js';

// The profiles the runs create and delete: never one to put back.
const TOOL_PROFILE_IDS = new Set([CALIBRATION_PROFILE_ID, SETUP_PROFILE_ID, RUN_PROFILE_ID]);
const isToolProfile = id => TOOL_PROFILE_IDS.has(id);
// A stop sent before the machine reported the process active may never show one; end the wait after this.
const STOP_GRACE_MS = 3000;
const START_STATE_POLL_MS = 100;
// A clean-up cut off by a lost connection starts again with the next one; a link that keeps dropping ends it.
const CLEAN_UP_TRIES = 5;
// How much later than this run's last report a process may seem to have started and still be this run: the first report
// after a reconnect may arrive late.
const SAME_RUN_MARGIN_MS = 5000;

// The machine refused the start for these Error-level warnings, and a run does not override them: it would pump the tank
// dry.
const WARNINGS_NOT_OVERRIDDEN = new Set(['water']);

// One run at a time: a second one started during the first one's set-up or clean-up would select its own profile under
// the first one's start, or start on the profile the first one just put back. A run outlives its page, so a remounted
// tool cannot tell by itself.
const runInProgress = signal(false);
// The profile the last run was to put back. A run whose restore failed left a tool's profile selected; the next run puts
// this one back instead.
let lastRestorable = null;

// Why a run may not start now, or null; reactive, for start buttons.
export const calibrationBlock = () => startBlock(machine.value, runInProgress.value);

// The text for a run refused at its start; also shown beside the disabled start button.
export function startBlockText(block) {
  switch (block) {
    case START_BLOCK.DISCONNECTED:
      return t`Not connected to the machine`;
    case START_BLOCK.RUN_IN_PROGRESS:
      return t`Another run is in progress.`;
    case START_BLOCK.STEAM:
      return t`Leave Steam mode first.`;
    case START_BLOCK.NOT_READY:
      return t`The machine is not ready.`;
    case START_BLOCK.BUSY:
      return t`Another process is running on the machine. Start again when it has ended.`;
    default:
      return null;
  }
}

export const otherProcessText = () =>
  t`A process started on the machine at the same moment, so this run did not start. That process was left running.`;

// For a run that ended with another process reported: the run sent neither its stop nor Standby.
export const leftToOtherText = () =>
  t`Another process was running on the machine, so this run left it running and did not put the machine in Standby.`;

// Its rejection means that the connection was lost or that no answer came in time, so that this request and the sends
// before it may not have reached the machine; its answer means that they did, because it handles messages in order.
const requestWhileConnected = (apiService, message) =>
  new Promise((resolve, reject) => {
    const dispose = effect(() => {
      if (!machine.value.connected) reject(new Error(t`Not connected to the machine`));
    });
    apiService.request(message).then(resolve, reject).finally(dispose);
  });

const restoreFailed = (message, log) =>
  log(t`Could not restore previous profile: ${message}`, 'warn');

async function restoreProfile(apiService, id, log) {
  let target = id;
  if (!target) {
    // Never leave the machine on the tool's profile, which is about to be deleted.
    const list = await requestWhileConnected(apiService, {
      tp: 'req:profiles:list',
      minimal: true,
    });
    if (list?.error) {
      restoreFailed(list.error, log);
      return;
    }
    const others = list?.profiles?.filter(p => !isToolProfile(p.id) && !p.utility) ?? [];
    target = (others.find(p => p.favorite) ?? others[0])?.id;
  }
  if (!target) {
    log(t`No other profile found to switch back to.`, 'warn');
    return;
  }
  const response = await requestWhileConnected(apiService, {
    tp: 'req:profiles:select',
    id: target,
  });
  if (response?.error) restoreFailed(response.error, log);
}

async function deleteProfile(apiService, id, log) {
  const response = await requestWhileConnected(apiService, { tp: 'req:profiles:delete', id });
  if (response?.error) {
    const message = response.error;
    log(t`Could not delete calibration profile: ${message}`, 'warn');
  }
}

/**
 * Runs one calibration profile on the machine: save and select the profile, brew mode, start, wait for the end; then
 * Standby, put the previous profile back and delete the calibration profile, so that the machine is not left on it. All of
 * that needs this page to stay open.
 *
 * It never takes over another process: it does not start while the machine reports one active or while the socket is
 * down, and it checks again before it changes the mode and before it starts the process. The machine starts whatever its
 * mode and selected profile say, so the start also needs Brew mode and this run's profile reported. A process the
 * machine reports that is not this run's (by its phase name) ends the run's wait, and is then neither stopped nor put in
 * Standby.
 *
 * With the connection down, a requested stop and the clean-up wait for it, however long that takes. The machine's first
 * report then decides what is still to do: only this run's own process is stopped, and a mode or profile that somebody
 * chose at the machine in the meantime stays.
 *
 * Options: `profile` to run; `prepare()`, awaited before anything on the machine changes, whose error refuses the run;
 * `record` to fetch the shot log; `log(message, tone)` for the user; `onStep(step)`, called as the run reaches 'save',
 * 'select', 'brew', 'snapshot' (recorded runs), 'start', 'download' (recorded runs), then in its clean-up 'standby' or
 * 'left-to-other' (brew mode was set: Standby is sent, or held back for another process), 'restore' and 'delete', again
 * for each time a lost connection makes the clean-up start over.
 *
 * Returns { stop, done }. stop() ends the run early. done resolves, after the clean-up, to { stopped, shot,
 * leftToOther }. leftToOther is set when another process was reported during the run or at its end: Standby was then
 * not sent, and the machine is still running that process. shot is the parsed shot log when `record` is set and the
 * run was not stopped; else null. It rejects with an Error whose message is for the user: the run's own
 * error, else the clean-up's: a mode or profile changed at the machine while the connection was down, or the error that
 * cut the clean-up off for the last time.
 */
export function startCalibrationShot(
  apiService,
  { profile, record, log, prepare = async () => {}, onStep = () => {} },
) {
  const listeners = [];
  let disposeGapEffect = () => {};
  let stopRequested = false;
  let activated = false;
  let own = false; // the machine reported this run's process active
  let lastOwnAt = null; // ... and when it last did
  let lastOwnElapsed = null; // ... with this elapsed time (ms)
  let ended = false; // ... and then no longer
  let gap = false; // the connection was lost since the machine last reported whether a process is active
  let changedInGap = false; // ... and its first report after that showed another mode or profile than the run's
  let other = false; // the machine reported another process active
  let stopSent = false;
  let brewModeSet = false;
  let endWait = null; // { resolve, reject } while waiting for the end of the process
  let savedId = null;
  let savedWake = null;
  let leftToOther = false;

  const listen = (type, handler) => listeners.push([type, apiService.on(type, handler)]);
  const detach = () => {
    for (const [type, id] of listeners) apiService.off(type, id);
    listeners.length = 0;
    disposeGapEffect();
  };

  const sendStop = () => {
    if (stopSent) return;
    stopSent = true;
    apiService.send({ tp: 'req:process:deactivate' });
  };

  // Until the machine reports this run's process, a deactivate could end another one: the stop waits for that report.
  const stop = () => {
    if (stopRequested) return;
    stopRequested = true;
    if (!activated) return;
    const wait = endWait;
    // With the connection down no report of the end can come: go on to the clean-up, which waits for the connection and
    // then sends the stop.
    if (!machine.value.connected) {
      wait?.resolve();
      return;
    }
    // After a reconnect, the process may be another one until the machine's first report says whose it is.
    if (own && !ended && !gap) {
      // The socket can be closed already while the app still counts as connected.
      try {
        sendStop();
      } catch {
        wait?.resolve();
        return;
      }
    }
    setTimeout(() => wait?.resolve(), STOP_GRACE_MS);
  };

  // The machine reports a refusal inside a normal answer. A refused save or select leaves another profile selected, which
  // a start would then brew.
  const requestAccepted = async (message, refusedText = reason => reason) => {
    const response = await apiService.request(message);
    if (response?.error) throw new Error(refusedText(response.error));
    return response;
  };
  const profileRefusedText = reason =>
    t`The machine did not take this run's profile (${reason}), so nothing was started. Wait a moment and try again.`;

  const waitForEnd = () =>
    new Promise((resolve, reject) => {
      let startSentAt = Date.now();
      const timer = setTimeout(
        () => reject(new Error(t`Timeout waiting for shot to finish (5min).`)),
        SHOT_END_TIMEOUT_MS,
      );
      const settle = fn => value => {
        clearTimeout(timer);
        endWait = null;
        fn(value);
      };
      endWait = { resolve: settle(resolve), reject: settle(reject) };
      // Error-level warnings (e.g. still heating) park the start behind a confirmation only Home shows.
      listen('evt:brew:confirm', m => {
        // Only this run's own start is confirmed here, and only while it is pending.
        if (!endWait || own || other) return;
        if (stopRequested) {
          endWait.resolve();
          try {
            apiService.send({ tp: 'req:brew:confirm:cancel' });
          } catch {
            // The confirmation then stays on the machine's screen; the run has ended either way.
          }
          return;
        }
        const active = activeWarnings(parseWarningStates(m.warn));
        const blocking = active
          .filter(w => w.level === WARNING_LEVEL.ERROR && WARNINGS_NOT_OVERRIDDEN.has(w.key))
          .map(w => w.label);
        if (blocking.length) {
          const reasons = blocking.join(', ');
          endWait?.reject(new Error(t`The run did not start: ${reasons}.`));
          try {
            apiService.send({ tp: 'req:brew:confirm:cancel' });
          } catch {
            // The confirmation then stays on the machine's screen; the run has failed either way.
          }
          return;
        }
        const warnings = active.map(w => w.label).join(', ') || t`unknown`;
        log(t`Starting despite warnings: ${warnings}`, 'warn');
        startSentAt = Date.now();
        apiService.send({ tp: 'req:process:activate', ignoreWarnings: true });
      });
      listen('evt:brew:confirm:cancel', () =>
        endWait?.reject(new Error(t`Shot start was cancelled on the machine.`)),
      );
      disposeGapEffect = effect(() => {
        if (!machine.value.connected) gap = true;
      });
      listen('evt:status', m => {
        // State-only frames carry no process key; only telemetry frames say whether it's active.
        let seen = processInFrame(m, profile);
        if (seen === null) return;
        // Without a lost connection, a report that seems to start later is only a late one.
        if (
          seen === 'own' &&
          (ended || restarted(m.process) || (gap && startedAfterOwn(m.process)))
        )
          seen = 'other';
        if (gap) {
          const { mode, selectedProfileId } = machine.value.status;
          changedInGap ||= mode !== MODE_BREW || selectedProfileId !== profile.id;
          gap = false;
        }
        if (seen === 'own') {
          own = true;
          lastOwnAt = Date.now();
          lastOwnElapsed = m.process.e;
          if (stopRequested) sendStop();
          return;
        }
        if (seen === 'other') other = true;
        if (own) {
          // Only one process runs at a time: another one, or none, means this run's has ended.
          ended = true;
          endWait?.resolve();
        } else if (other) {
          // The start was ignored because that process was already running.
          endWait?.reject(new Error(otherProcessText()));
        } else if (Date.now() - startSentAt > START_TIMEOUT_MS) {
          // Counted only on a report that nothing runs: with the connection lost the run may well have started.
          endWait?.reject(new Error(t`The machine did not start the run.`));
        }
      });
    });

  // The index entry lands after extended recording: take the saved event, poll index.bin as fallback.
  const waitForSavedShot = async preIds => {
    for (let attempt = 1; attempt <= SHOT_SAVED_POLL_RETRIES; attempt++) {
      if (savedId !== null) return savedId;
      const fresh = (await fetchShotIndex())
        .filter(e => !preIds.has(e.id))
        .sort((a, b) => b.timestamp - a.timestamp);
      if (fresh.length) return fresh[0].id;
      if (attempt === SHOT_SAVED_POLL_RETRIES) break;
      await new Promise(resolve => {
        const timer = setTimeout(resolve, SHOT_SAVED_POLL_DELAY_MS);
        savedWake = () => {
          clearTimeout(timer);
          resolve();
        };
      });
      savedWake = null;
    }
    throw new Error(t`New shot did not appear in history — was it cancelled?`);
  };

  // Before each step that would end or take over a running process; the requests before it give the machine's reports
  // time to arrive. Synchronous up to the send that follows, so nothing can slip in between here.
  const checkStillFree = () => {
    if (processActive(machine.value.status)) {
      other = true;
      throw new Error(otherProcessText());
    }
  };

  // Resolves once the machine reports Brew mode and this run's profile; someone may change either at the machine.
  const waitForStartState = async () => {
    const deadline = Date.now() + START_STATE_TIMEOUT_MS;
    for (;;) {
      checkStillFree();
      const { mode, selectedProfileId } = machine.value.status;
      if (stopRequested || (mode === MODE_BREW && selectedProfileId === profile.id)) return;
      if (Date.now() >= deadline) break;
      await new Promise(r => setTimeout(r, START_STATE_POLL_MS));
    }
    // The machine ignores the mode change while it is not ready.
    const block = startBlock(machine.value);
    if (block === START_BLOCK.DISCONNECTED || block === START_BLOCK.NOT_READY) {
      throw new Error(startBlockText(block));
    }
    throw new Error(t`The mode or profile was changed on the machine, so this run did not start.`);
  };

  // The steps up to the end of the process and, when recorded, its shot log. Refused at its start, it changes nothing.
  const runShot = async () => {
    onStep('save');
    await requestAccepted({ tp: 'req:profiles:save', profile }, profileRefusedText);
    onStep('select');
    await requestAccepted({ tp: 'req:profiles:select', id: profile.id }, profileRefusedText);
    if (stopRequested) return { stopped: true, shot: null };
    // The machine ends a running process when the mode changes.
    checkStillFree();
    onStep('brew');
    apiService.send({ tp: 'req:change-mode', mode: MODE_BREW });
    brewModeSet = true;
    await new Promise(r => setTimeout(r, POST_MODE_SETTLE_MS));

    let preIds = null;
    if (record) {
      onStep('snapshot');
      preIds = new Set((await fetchShotIndex()).map(e => e.id));
    }
    await waitForStartState();
    if (stopRequested) return { stopped: true, shot: null };
    onStep('start');

    // Subscribe before activating so a fast a:0→1→0 transition can't slip past the listener.
    const end = waitForEnd();
    if (record) {
      listen('evt:history-shot-saved', m => {
        if (typeof m.id !== 'number' || preIds.has(m.id)) return;
        savedId = m.id;
        savedWake?.();
      });
    }
    activated = true;
    try {
      apiService.send({ tp: 'req:process:activate' });
    } catch (e) {
      endWait?.resolve(); // else its timeout rejects later, with nobody waiting
      throw e;
    }
    await end;
    if (stopRequested || !record) {
      return { stopped: stopRequested, shot: null };
    }

    log(t`Shot finished. Waiting for it to be saved to history...`, 'ok');
    const shotId = await waitForSavedShot(preIds);
    if (stopRequested) return { stopped: true, shot: null };
    onStep('download');
    log(t`Downloading shot #${shotId}`);
    const shot = await fetchAndParseShot(shotId, msg => log(msg));
    return stopRequested ? { stopped: true, shot: null } : { stopped: false, shot };
  };

  // A run's elapsed time only grows. Unlike the clock, this holds for a report that arrives late.
  const restarted = process => lastOwnElapsed !== null && process.e < lastOwnElapsed;

  // The machine's first report of its process: it sends one every 500 ms while connected, after the mode and the selected
  // profile. The app's status from before a lost connection says nothing about what runs now.
  const nextReport = () =>
    new Promise(resolve => {
      const id = apiService.on('evt:status', m => {
        if (processInFrame(m, profile) === null) return;
        apiService.off('evt:status', id);
        resolve();
      });
    });

  // The phase name alone does not tell this run from a later one of the same profile, started at the machine or from
  // another tab while the connection was down. One process runs at a time, so a process that started after this run was
  // last reported is not this run.
  const startedAfterOwn = process =>
    lastOwnAt !== null &&
    Number.isFinite(process.e) &&
    Date.now() - process.e > lastOwnAt + SAME_RUN_MARGIN_MS;

  // One try at the clean-up, which throws when the connection is lost. `resumed`: after a reconnect whose first report
  // the run has not seen yet, or which showed another mode or profile. The status is then a report from after the
  // reconnect, which also shows what somebody did at the machine meanwhile. Returns the error to end the run with, or
  // null.
  const tryCleanUp = async (previousProfileId, resumed) => {
    const { status } = machine.value;
    let seen = processInFrame(status, profile);
    // A failed wait (timeout, lost connection) may leave the pump running.
    let mayRun = activated && !ended;
    if (resumed) {
      if (
        seen === 'own' &&
        (!mayRun || restarted(status.process) || startedAfterOwn(status.process))
      )
        seen = 'other';
      mayRun = seen === 'own';
      // Known from here on, also to a later try and to the messages about what is still waiting.
      if (!mayRun) ended = true;
    }
    // Either would end another process: one reported at any time during the run, or the one reported now.
    leftToOther = other || seen === 'other';
    if (mayRun && !leftToOther) apiService.send({ tp: 'req:process:deactivate' });

    const profileKept = !resumed || status.selectedProfileId === profile.id;
    const modeKept = !resumed || mayRun || (status.mode === MODE_BREW && profileKept);
    let error = null;
    if (brewModeSet && leftToOther) {
      onStep('left-to-other');
    } else if (brewModeSet && modeKept) {
      // Standby after every run, whatever the mode was before: brew mode would heat the boiler to the restored
      // profile's temperature while the user weighs the water.
      onStep('standby');
      apiService.send({ tp: 'req:change-mode', mode: MODE_STANDBY });
    } else if (brewModeSet && status.mode !== MODE_STANDBY) {
      error = new Error(
        t`The mode or profile was changed on the machine while the connection was down, so this run did not put it in Standby.`,
      );
    }
    if (profileKept) {
      onStep('restore');
      await restoreProfile(apiService, previousProfileId, log);
    }
    onStep('delete');
    await deleteProfile(apiService, profile.id, log);
    return error;
  };

  // Returns the error to end the run with, or null.
  const cleanUp = async previousProfileId => {
    detach();
    for (let tries = 1; ; tries++) {
      const needsReport = tries > 1 || gap || !machine.value.connected;
      if (needsReport) {
        // A try can also end on a request without an answer, with the connection up: nothing waits for it then.
        if (!machine.value.connected) {
          log(
            activated && !ended
              ? t`The stop is waiting for the connection. To stop the run now, stop it at the machine.`
              : t`Restoring the previous profile is waiting for the connection.`,
            'warn',
          );
        }
        await nextReport();
      }
      try {
        return await tryCleanUp(previousProfileId, needsReport || changedInGap);
      } catch (e) {
        if (tries < CLEAN_UP_TRIES) continue;
        const reason = e.message;
        if (activated && !ended) log(t`Could not stop the run: ${reason}`, 'warn');
        else restoreFailed(reason, log);
        return e;
      }
    }
  };

  const run = async () => {
    // Refused before anything on the machine changes; nothing to put back.
    const checkStart = () => {
      const block = startBlock(machine.value);
      if (block) throw new Error(startBlockText(block));
    };
    checkStart();
    await prepare();
    if (stopRequested) return { stopped: true, shot: null };
    checkStart();
    const selected = machine.value.status.selectedProfileId;
    if (selected && !isToolProfile(selected)) lastRestorable = selected;
    const previousProfileId = lastRestorable;
    let result;
    try {
      result = await runShot();
    } catch (e) {
      await cleanUp(previousProfileId);
      throw e;
    }
    const cleanUpError = await cleanUp(previousProfileId);
    if (cleanUpError) throw cleanUpError;
    return result;
  };

  const runAlone = async () => {
    const block = calibrationBlock();
    if (block) throw new Error(startBlockText(block));
    runInProgress.value = true;
    try {
      const result = await run();
      // Read after run()'s clean-up has decided on Standby.
      return { ...result, leftToOther };
    } finally {
      runInProgress.value = false;
    }
  };
  const done = runAlone();
  return { stop, done };
}
