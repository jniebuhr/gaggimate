import { computed } from '@preact/signals';
import { useEffect, useId, useRef } from 'preact/hooks';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faSpinner } from '@fortawesome/free-solid-svg-icons/faSpinner';
import { t } from '@lingui/core/macro';
import { Trans, useLingui } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import {
  SETUP_FLOW,
  SETUP_MAX_S,
  holdPhaseName,
  parseGrams,
} from '../../utils/kitchenScaleCalibration.js';
import { PrimaryButton, SecondaryButton } from './Buttons.jsx';
import { useConfirmAction } from '../../hooks/useConfirmAction.js';
import { calibrationBlock, startBlockText } from '../../utils/calibrationRun.js';
import { HOLD_SECONDS, STEP, useKitchenScaleCalibration } from './useKitchenScaleCalibration.js';

const SHORT_S = HOLD_SECONDS[STEP.SHORT];
const LONG_S = HOLD_SECONDS[STEP.LONG];

const connected = computed(() => machine.value.connected);
// A run does not start while the socket is down or another process runs.
const blocked = computed(calibrationBlock);
const live = computed(() => {
  const s = machine.value.status;
  return { pressure: s.currentPressure, flow: s.currentFlow, process: s.process };
});

const STEPS_PER_PRESSURE = [STEP.SETUP, STEP.SHORT, STEP.LONG];

export default function KitchenScaleCalibration({ onApplied, onOpenChange }) {
  const c = useKitchenScaleCalibration({ onApplied });
  const open = c.step !== STEP.INTRO;
  useEffect(() => onOpenChange(open), [open, onOpenChange]);

  return (
    <div className='space-y-4'>
      {c.step === STEP.INTRO && <Intro c={c} />}
      {STEPS_PER_PRESSURE.includes(c.step) && <RunStep c={c} />}
      {c.step === STEP.SUMMARY && <Summary c={c} />}
    </div>
  );
}

// Above the buttons, where a phone's keyboard does not cover it.
function Notices({ c, blockedText = null }) {
  return (
    <>
      {c.error && (
        <div role='alert' className='alert alert-error text-sm'>
          <span>{c.error}</span>
        </div>
      )}
      {c.warnings.map(({ key, text }) => (
        <div key={key} role='alert' className='alert alert-warning text-sm'>
          <span>{text}</span>
        </div>
      ))}
      {blockedText && (
        <div role='status' className='alert alert-warning text-sm'>
          <span>{blockedText}</span>
        </div>
      )}
    </>
  );
}

// On a phone the main button has a row of its own.
const MAIN_BUTTON = 'w-full sm:w-auto';

function Buttons({ children }) {
  return <div className='flex flex-wrap justify-end gap-2'>{children}</div>;
}

function Intro({ c }) {
  const { t } = useLingui();
  return (
    <>
      <p className='text-sm'>
        <Trans>Fill the tank. Put a jug of at least 0.7 l under the steam wand.</Trans>
      </p>
      <ol className='list-decimal space-y-1 pl-5 text-sm'>
        <li>
          <Trans>Set the steam valve while the machine holds 1 bar.</Trans>
        </li>
        <li>
          <Trans>
            Weigh the water of a {SHORT_S} s run and of a {LONG_S} s run.
          </Trans>
        </li>
        <li>
          <Trans>Do the same at 9 bar.</Trans>
        </li>
      </ol>
      <Notices c={c} blockedText={connected.value ? null : t`Not connected to the machine`} />
      <Buttons>
        <PrimaryButton className={MAIN_BUTTON} onClick={c.begin} disabled={!connected.value}>
          <Trans>Start calibration</Trans>
        </PrimaryButton>
      </Buttons>
    </>
  );
}

function StepHeader({ c }) {
  const { t } = useLingui();
  const runTitle = seconds => t`${seconds} s run`;
  const titles = {
    [STEP.SETUP]: t`Set the steam valve`,
    [STEP.SHORT]: runTitle(SHORT_S),
    [STEP.LONG]: runTitle(LONG_S),
  };
  const perPressure = STEPS_PER_PRESSURE.length;
  const number = c.index * perPressure + STEPS_PER_PRESSURE.indexOf(c.step) + 1;
  const total = c.pressures.length * perPressure;
  const pressure = c.pressure;
  return (
    <div className='flex items-baseline justify-between'>
      <h3 className='font-semibold'>
        {pressure} bar · {titles[c.step]}
      </h3>
      <span className='text-base-content/60 text-xs'>{t`Step ${number} of ${total}`}</span>
    </div>
  );
}

function RunStep({ c }) {
  const pressure = c.pressure;
  const setupFlow = SETUP_FLOW[pressure];
  const isSetup = c.step === STEP.SETUP;
  const holdSeconds = HOLD_SECONDS[c.step];
  const measured = isSetup ? null : c.run[c.step];

  let instruction = null;
  if (isSetup) {
    instruction = (
      <Trans>
        Start the run, then turn the steam valve until the pressure is {pressure} bar and the flow
        at least {setupFlow} ml/s. The run stops by itself.
      </Trans>
    );
  } else if (!measured) {
    instruction = (
      <Trans>Empty and tare the jug, and put it back. Leave the valve where it is.</Trans>
    );
  }

  return (
    <>
      <StepHeader c={c} />
      {instruction && <p className='text-sm'>{instruction}</p>}
      {c.running && <LivePanel pressure={pressure} holdSeconds={holdSeconds} advice={c.advice} />}
      {measured && !c.running ? <WeightForm key={c.step} c={c} /> : <RunButtons c={c} />}
    </>
  );
}

function RunButtons({ c }) {
  const { t } = useLingui();
  if (c.running) {
    return (
      <>
        <Notices c={c} />
        <Buttons>
          <button type='button' className={`btn btn-error ${MAIN_BUTTON}`} onClick={c.stop}>
            <Trans>Stop</Trans>
          </button>
        </Buttons>
      </>
    );
  }
  const canStart = !blocked.value;
  return (
    <>
      <Notices c={c} blockedText={startBlockText(blocked.value)} />
      <Buttons>
        <CancelButton c={c} />
        <BackButton c={c} />
        {c.step !== STEP.SETUP && (
          <SecondaryButton onClick={c.repeatSetup} disabled={!canStart}>
            <Trans>Repeat set-up</Trans>
          </SecondaryButton>
        )}
        <PrimaryButton className={MAIN_BUTTON} onClick={c.start} disabled={!canStart}>
          {t`Start run`}
        </PrimaryButton>
      </Buttons>
    </>
  );
}

// Asks before it drops a set valve or a weight.
function CancelButton({ c }) {
  const { t } = useLingui();
  const { armed, armOrRun } = useConfirmAction();
  const nothingDone = c.index === 0 && c.step === STEP.SETUP;
  return (
    <SecondaryButton
      className={`mr-auto ${armed ? 'text-error' : ''}`}
      onClick={() => (nothingDone ? c.reset() : armOrRun(c.reset))}
      disabled={c.saving}
    >
      {armed ? t`Discard the calibration?` : t`Cancel`}
    </SecondaryButton>
  );
}

// From the long run to the short run's weight, and from the summary to the last weight.
function BackButton({ c }) {
  if (c.step !== STEP.LONG && c.step !== STEP.SUMMARY) return null;
  return (
    <SecondaryButton onClick={c.back} disabled={c.saving}>
      <Trans>Back</Trans>
    </SecondaryButton>
  );
}

// What the scale shows after a measuring run.
function WeightForm({ c }) {
  const { t } = useLingui();
  const input = useRef(null);
  const hintId = useId();
  useEffect(() => input.current?.focus(), []);
  const grams = c.grams[c.step] ?? '';
  const valid = !Number.isNaN(parseGrams(grams));
  const estimated = c.run[c.step].pumped.toFixed(0);
  return (
    <form
      className='space-y-4'
      onSubmit={e => {
        e.preventDefault();
        if (valid) c.next();
      }}
    >
      <label className='bg-base-200 flex items-center justify-between gap-4 rounded-md p-4'>
        <span>
          <Trans>Water in the jug (g)</Trans>
        </span>
        <input
          ref={input}
          type='text'
          inputMode='decimal'
          autoComplete='off'
          aria-describedby={hintId}
          className='input input-bordered w-28 text-right font-mono text-lg'
          value={grams}
          onInput={e => c.setGrams(c.step, e.target.value)}
        />
      </label>
      <p id={hintId} role='status' className='text-base-content/70 text-sm'>
        {grams.trim() && !valid
          ? t`Enter the grams as a number.`
          : t`Machine estimate: ${estimated} ml`}
      </p>
      <Notices c={c} blockedText={c.error ? startBlockText(blocked.value) : null} />
      <Buttons>
        <CancelButton c={c} />
        <BackButton c={c} />
        {c.error && (
          <SecondaryButton onClick={c.repeatSetup} disabled={!!blocked.value}>
            <Trans>Repeat set-up</Trans>
          </SecondaryButton>
        )}
        <SecondaryButton onClick={c.discardRun}>
          <Trans>Repeat run</Trans>
        </SecondaryButton>
        <button type='submit' className={`btn btn-primary ${MAIN_BUTTON}`} disabled={!valid}>
          <Trans>Next</Trans>
        </button>
      </Buttons>
    </form>
  );
}

function adviceText(advice) {
  if (advice === 'open') return t`Open the valve a little`;
  if (advice === 'close') return t`Close the valve a little`;
  if (advice === 'hold') return t`Good, leave it there`;
  return t`Please wait...`;
}

// Read from the machine, with a hand on the steam valve: what to do is the largest text.
function LivePanel({ pressure, holdSeconds, advice }) {
  const { t } = useLingui();
  const { pressure: current, flow, process } = live.value;
  const holding = process?.a === 1 && process?.l === holdPhaseName(pressure);
  const elapsed = Math.floor((process?.pp || 0) / 1000);
  const held = holding ? Math.min(holdSeconds, elapsed) : 0;
  const left = Math.max(0, SETUP_MAX_S - elapsed);
  const bar = Number.isFinite(current) ? current.toFixed(2) : '—';
  const mlPerSecond = Number.isFinite(flow) ? flow.toFixed(1) : '—';
  const valveGood = process?.a === 1 && holdSeconds === undefined && advice === 'hold';
  let state = t`Please wait...`;
  if (process?.a === 1) {
    if (holdSeconds === undefined) state = adviceText(advice);
    else if (holding) state = t`Measuring: ${held} of ${holdSeconds} s`;
    else state = t`Building pressure...`;
  }
  return (
    <div
      className={`${valveGood ? 'bg-success text-success-content' : 'bg-neutral text-neutral-content'} space-y-2 rounded-md p-4`}
    >
      <div className='flex items-center gap-3 text-lg font-semibold sm:text-3xl'>
        <FontAwesomeIcon icon={faSpinner} spin size='xs' aria-hidden='true' />
        <span role='status'>{state}</span>
      </div>
      <div className='flex flex-wrap items-baseline gap-x-6 font-mono text-xl sm:text-2xl'>
        <span>{bar} bar</span>
        <span>{mlPerSecond} ml/s</span>
        {process?.a === 1 && holdSeconds === undefined && (
          <span className='ml-auto text-sm opacity-70'>{t`${left} s left`}</span>
        )}
      </div>
    </div>
  );
}

function Summary({ c }) {
  const { t } = useLingui();
  return (
    <>
      <h3 className='font-semibold'>{t`Pump flow (ml/s)`}</h3>
      <table className='table-sm table whitespace-nowrap'>
        <thead>
          <tr>
            <th />
            <th className='text-right'>{t`Before`}</th>
            <th className='text-right'>{t`New`}</th>
          </tr>
        </thead>
        <tbody>
          {c.changes.map(({ pressure, from, to }) => (
            <tr key={pressure}>
              <th>{pressure} bar</th>
              <td className='text-right font-mono'>{from}</td>
              <td className='text-right font-mono font-semibold'>
                {to} ({percentText(from, to)})
              </td>
            </tr>
          ))}
        </tbody>
      </table>
      <p className='text-sm'>
        <Trans>Close the steam valve.</Trans>
      </p>
      {c.saved && (
        <div role='status' className='alert alert-success text-sm'>
          <span>
            <Trans>Saved to machine.</Trans>
          </span>
        </div>
      )}
      <Notices c={c} />
      <Buttons>
        {c.saved ? (
          <PrimaryButton className={MAIN_BUTTON} onClick={c.reset}>
            <Trans>Done</Trans>
          </PrimaryButton>
        ) : (
          <>
            <CancelButton c={c} />
            <BackButton c={c} />
            <PrimaryButton className={MAIN_BUTTON} onClick={c.apply} disabled={c.saving}>
              {c.saving && <FontAwesomeIcon icon={faSpinner} spin />}
              {c.saving ? t`Saving...` : t`Save to machine`}
            </PrimaryButton>
          </>
        )}
      </Buttons>
    </>
  );
}

function percentText(from, to) {
  const percent = Math.round((to / from - 1) * 100);
  if (percent === 0) return '±0 %';
  return `${percent > 0 ? '+' : '−'}${Math.abs(percent)} %`;
}
