import { useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faPlus } from '@fortawesome/free-solid-svg-icons/faPlus';
import { faTrashCan } from '@fortawesome/free-solid-svg-icons/faTrashCan';
import { faChevronDown } from '@fortawesome/free-solid-svg-icons/faChevronDown';
import { faChevronRight } from '@fortawesome/free-solid-svg-icons/faChevronRight';
import Card from '../../components/Card.jsx';
import { Tooltip } from '../../components/Tooltip.jsx';
import { finalYield } from './brewProgram.js';
import { phaseOptionKeys, removePhaseOption } from './adaptiveOptions.js';

function Toggle({ id, label, checked, onChange }) {
  return (
    <div className='form-control'>
      <label className='mb-2 block text-sm font-medium' htmlFor={id}>
        {label}
      </label>
      <input
        id={id}
        type='checkbox'
        className='toggle toggle-primary'
        checked={!!checked}
        onChange={e => onChange(e.currentTarget.checked)}
      />
    </div>
  );
}

export function AdaptiveToggle({ settings, onChange }) {
  const { t } = useLingui();
  return (
    <Toggle
      id='adaptive-enabled'
      label={t`Adaptive brew control`}
      checked={settings?.enabled}
      onChange={enabled =>
        onChange({
          ...settings,
          enabled,
          staleSampleMs: settings?.staleSampleMs || 1500,
          pausePumpedMl: settings?.pausePumpedMl || 120,
          maxShotSeconds: settings?.maxShotSeconds || 45,
        })
      }
    />
  );
}

function NumberField({
  id,
  label,
  unit,
  value,
  min = 0,
  max,
  step = 'any',
  onChange,
  onRemove,
  placeholder,
  required = false,
}) {
  const { t } = useLingui();
  return (
    <div className='form-control min-w-0'>
      <label htmlFor={id} className='mb-2 block text-sm font-medium'>
        {label}
      </label>
      <div className='flex gap-2'>
        <label className='input w-full min-w-0' htmlFor={id}>
          <input
            className='min-w-0 grow'
            id={id}
            type='number'
            min={min}
            max={max}
            step={step}
            required={required}
            value={value}
            placeholder={placeholder}
            onChange={e => onChange(e.currentTarget.valueAsNumber)}
          />
          <span>{unit}</span>
        </label>
        {onRemove && (
          <button
            type='button'
            className='join-item btn btn-outline text-error'
            aria-label={t`Remove ${label}`}
            onClick={onRemove}
          >
            <FontAwesomeIcon icon={faTrashCan} />
          </button>
        )}
      </div>
    </div>
  );
}

function Disclosure({ title, open, onToggle, children }) {
  return (
    <div className='space-y-3'>
      <button
        type='button'
        className='btn btn-ghost btn-sm h-auto max-w-full justify-start px-0 py-1 text-left'
        aria-expanded={open}
        onClick={onToggle}
      >
        <FontAwesomeIcon icon={open ? faChevronDown : faChevronRight} />
        {title}
      </button>
      {open && children}
    </div>
  );
}

export function AdaptiveSettings({ settings: a, phases, dose, onChange, problem }) {
  const { t } = useLingui();
  const [expanded, setExpanded] = useState(false);
  const drain = a.mode === 'drain';
  const grams = finalYield(phases, dose);
  const time = a.targetShotSeconds;
  const change = (key, value) => onChange({ ...a, [key]: value });
  const needsTuning =
    !drain &&
    phases.some(phase => phase.adaptive?.targetOutflow > 0) &&
    (!(a.maxFlowCorrection > 0) || !(a.correctionSlewPerSecond > 0));
  const limits = [
    ['maxShotSeconds', t`Shot time limit`, 's', 1, 600, 45],
    ['pausePumpedMl', t`Water limit`, 'ml', 1, 500, 120],
    ['staleSampleMs', t`Scale timeout`, 'ms', 500, 5000, 1500],
    ['tailSeconds', t`Prediction tail`, 's', 0, 3, 0],
    ['correctionSlewPerSecond', t`Flow adjustment rate`, 'ml/s²', 0, 1, 0],
    ...(!drain ? [['maxFlowCorrection', t`Max flow correction`, 'ml/s', 0, 2, 0]] : []),
  ];
  const retention = (
    <>
      <NumberField
        id='pauseRetentionMl'
        label={t`Pause at retained water`}
        unit='ml'
        max={100}
        value={a.pauseRetentionMl ?? 0}
        onChange={n => change('pauseRetentionMl', n || 0)}
      />
      <NumberField
        id='resumeRetentionMl'
        label={t`Resume at retained water`}
        unit='ml'
        max={100}
        value={a.resumeRetentionMl ?? 0}
        onChange={n => change('resumeRetentionMl', n || 0)}
      />
    </>
  );
  const invalidRetention =
    (a.pauseRetentionMl || a.resumeRetentionMl) && !(a.pauseRetentionMl > a.resumeRetentionMl);
  const cap = a.maxShotSeconds ?? 45;
  const water = a.pausePumpedMl ?? 120;
  return (
    <Card sm={10} title={t`Adaptive brew control`}>
      <div className='grid grid-cols-1 gap-4 sm:grid-cols-2'>
        <div className='form-control'>
          <label className='mb-2 block text-sm font-medium' htmlFor='adaptive-mode'>
            <Trans>Control strategy</Trans>
          </label>
          <select
            id='adaptive-mode'
            className='select select-bordered w-full'
            value={a.mode ?? 'track'}
            onChange={e => change('mode', e.currentTarget.value)}
          >
            <option value='track'>
              <Trans>Track outflow (espresso)</Trans>
            </option>
            <option value='drain'>
              <Trans>Limit by drainage (gravity)</Trans>
            </option>
          </select>
        </div>
        {(!drain || time > 0) && (
          <NumberField
            id='targetShotSeconds'
            label={t`Target shot time`}
            unit='s'
            placeholder={t`Off`}
            value={time || ''}
            onRemove={drain && time > 0 ? () => change('targetShotSeconds', 0) : undefined}
            onChange={n => change('targetShotSeconds', n || 0)}
          />
        )}
        {drain && (
          <p className='self-end text-sm'>
            <Trans>
              Pause when estimated retained water reaches the upper limit. Resume at the lower
              limit.
            </Trans>
          </p>
        )}
        {drain && retention}
      </div>
      {!drain && (
        <p className='text-base-content/70 text-sm'>
          {grams > 0 && <Trans>Final yield: {Number(grams.toFixed(2))} g.</Trans>}{' '}
          <Trans>Leave time blank for phase control. Timing includes pre-infusion.</Trans>
        </p>
      )}
      {needsTuning && (
        <p className='text-sm' role='status'>
          <Trans>
            To track a fixed outflow, set both Max flow correction and Flow adjustment rate above
            zero.
          </Trans>
          {!expanded && (
            <button type='button' className='btn btn-link btn-sm' onClick={() => setExpanded(true)}>
              <Trans>Edit limits</Trans>
            </button>
          )}
        </p>
      )}
      <Disclosure
        title={
          !drain && (a.pauseRetentionMl || a.resumeRetentionMl)
            ? t`Limits and tuning · ${cap} s / ${water} ml · ${a.pauseRetentionMl} / ${a.resumeRetentionMl ?? 0} ml retained`
            : t`Limits and tuning · ${cap} s / ${water} ml`
        }
        open={expanded || Boolean(!drain && invalidRetention)}
        onToggle={() => setExpanded(!expanded)}
      >
        <div className='grid grid-cols-1 gap-4 sm:grid-cols-2'>
          {limits.map(([key, label, unit, min, max, fallback]) => (
            <NumberField
              key={key}
              id={key}
              label={label}
              unit={unit}
              min={min}
              max={max}
              step={key === 'maxShotSeconds' || key === 'staleSampleMs' ? 1 : 'any'}
              value={a[key] ?? fallback}
              onChange={n => {
                setExpanded(true);
                change(key, Number.isFinite(n) ? n : fallback);
              }}
            />
          ))}
          {!drain && retention}
          <Toggle
            id='interpolateTemperature'
            label={t`Interpolate temperature during ramps`}
            checked={a.interpolateTemperature}
            onChange={value => change('interpolateTemperature', value)}
          />
        </div>
      </Disclosure>
      {problem && (
        <p role='alert' className='text-error text-sm'>
          {problem}
        </p>
      )}
    </Card>
  );
}

export function AdaptivePhaseOptions({ phase, settings, onChange }) {
  const { t } = useLingui();
  const [added, setAdded] = useState([]);
  const fields = {
    targetOutflow: [t`Target outflow`, 'g/s', 10],
    outflowBelow: [t`Outflow below`, 'g/s', 10],
    pressureBelow: [t`Pressure below`, 'bar', 16],
    minRetentionMl: [t`Minimum retained water`, 'ml', 100],
    maxRetentionMl: [t`Maximum retained water`, 'ml', 100],
    minimumDuration: [t`Minimum phase time`, 's', 120],
    holdDuration: [t`Condition hold time`, 's', 30],
    debounceMs: [t`Debounce`, 'ms', 10000],
    fallbackDuration: [t`Fallback time`, 's', 300],
  };
  const values = phase.adaptive ?? {};
  const active = phaseOptionKeys(values, added);
  const fixedAllowed =
    settings.mode !== 'drain' &&
    !(settings.targetShotSeconds > 0 && phase.phase === 'brew') &&
    phase.program?.flow === undefined;
  const choices = Object.keys(fields).filter(
    key => !active.includes(key) && (key !== 'targetOutflow' || fixedAllowed),
  );
  const add = key => {
    setAdded([...added, key]);
    requestAnimationFrame(() => document.getElementById(`adaptive-${key}`)?.focus());
  };
  return (
    <div className='space-y-3'>
      <div className='flex items-center gap-4'>
        <h3 className='text-lg font-medium'>
          <Trans>Adaptive phase settings</Trans>
        </h3>
        <div className='dropdown dropdown-end'>
          <Tooltip content={t`Add phase setting`}>
            <button
              type='button'
              className='join-item btn btn-sm btn-outline'
              disabled={!choices.length}
              aria-label={t`Add phase setting`}
              onClick={e => e.currentTarget.focus()}
            >
              <FontAwesomeIcon icon={faPlus} />
            </button>
          </Tooltip>
          <ul
            tabIndex='0'
            className='menu dropdown-content bg-base-100 rounded-box z-10 w-52 p-2 shadow-sm'
          >
            {choices.map(key => (
              <li key={key}>
                <button type='button' onClick={() => add(key)}>
                  {fields[key][0]}
                </button>
              </li>
            ))}
          </ul>
        </div>
      </div>
      {active.length > 0 && (
        <div className='grid grid-cols-1 gap-4 sm:grid-cols-2'>
          {active.map(key => {
            const [label, unit, max] = fields[key];
            const value = values[key];
            return (
              <NumberField
                key={key}
                id={`adaptive-${key}`}
                label={label}
                unit={unit}
                max={max}
                step={key === 'debounceMs' ? 1 : 'any'}
                value={value === -1 ? '' : (value ?? '')}
                onChange={n => {
                  setAdded([...new Set([...added, key])]);
                  onChange(
                    Number.isFinite(n) ? { ...values, [key]: n } : removePhaseOption(values, key),
                  );
                }}
                onRemove={() => {
                  setAdded(added.filter(k => k !== key));
                  onChange(removePhaseOption(values, key));
                }}
              />
            );
          })}
        </div>
      )}
      {active.some(k =>
        ['outflowBelow', 'pressureBelow', 'minRetentionMl', 'maxRetentionMl'].includes(k),
      ) && (
        <p className='text-base-content/70 text-sm'>
          <Trans>
            These exit conditions must all be met. Other phase stops still apply independently.
          </Trans>
        </p>
      )}
    </div>
  );
}

export function PhaseProgram({ phase, draft, editProgram }) {
  const [expanded, setExpanded] = useState(!!draft?.invalid);
  const { t } = useLingui();
  return (
    <Disclosure
      title={phase.program ? t`Phase program (JSON) · Configured` : t`Phase program (JSON)`}
      open={expanded || !!draft?.invalid}
      onToggle={() => setExpanded(draft?.invalid || !expanded)}
    >
      <div className='space-y-2'>
        <label className='block text-sm font-medium' htmlFor='phase-program'>
          <Trans>Phase program</Trans>
        </label>
        <p className='text-sm'>
          <Trans>
            Set flow, pressureLimit, temperature or exitWhen. Clear the field to remove the program.
          </Trans>
        </p>
        <textarea
          id='phase-program'
          className='textarea textarea-bordered w-full font-mono text-sm'
          rows={5}
          spellcheck={false}
          value={draft?.text ?? (phase.program ? JSON.stringify(phase.program, null, 2) : '')}
          placeholder={'{"flow":["min","baseFlow",["+","outflow",0.25]]}'}
          onInput={e => editProgram(e.currentTarget.value)}
          aria-invalid={!!draft?.invalid}
        />
        <details className='text-xs'>
          <summary className='cursor-pointer'>
            <Trans>Variables and operators</Trans>
          </summary>
          <p className='mt-2 font-mono'>
            baseFlow, pressureLimit, temperature, outflow, pumpFlow, pressure, weight, pumped,
            retention, phaseWeight, phasePumped, phaseSeconds, shotSeconds, firstDrop, targetWeight,
            targetShotSeconds
          </p>
          <p className='mt-2 font-mono'>
            {'["if", condition, yes, no] · [op, a, b] · + - * min max < >'}
          </p>
        </details>
      </div>
    </Disclosure>
  );
}
