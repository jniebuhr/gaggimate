import { adaptiveError, finalYield, validProgram } from './brewProgram.js';
import Card from '../../components/Card.jsx';
import { Spinner } from '../../components/Spinner.jsx';
import { ExtendedProfileChart } from '../../components/ExtendedProfileChart.jsx';
import { useState } from 'preact/hooks';
import { ExtendedPhase } from './ExtendedPhase.jsx';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faChevronLeft } from '@fortawesome/free-solid-svg-icons/faChevronLeft';
import { faChevronRight } from '@fortawesome/free-solid-svg-icons/faChevronRight';
import { faPlus } from '@fortawesome/free-solid-svg-icons/faPlus';
import { faTrashCan } from '@fortawesome/free-solid-svg-icons/faTrashCan';
import { ProfileMainInformation } from './ProfileMainInformation.jsx';
import { getProfilePhases, removePhaseAt, updatePhaseAt } from './profilePhases.js';
import { Trans, useLingui } from '@lingui/react/macro';

export function ExtendedProfileForm(props) {
  const { t } = useLingui();
  const { data, onChange, onSave, saving = true, pressureAvailable = false } = props;
  const phases = getProfilePhases(data);
  const [currentPhaseIndex, setCurrentPhaseIndex] = useState(0);

  const [drafts, setDrafts] = useState({});
  const enabled = !!data.adaptive?.enabled;
  const drain = data.adaptive?.mode === 'drain';
  const problem = adaptiveError(data.adaptive, phases, data.dose);
  const grams = finalYield(phases, data.dose);
  const invalidIndex = Object.keys(drafts).find(i => drafts[i].invalid);
  const blocked = !!problem || invalidIndex !== undefined;

  const onFieldChange = (field, value) => {
    onChange({
      ...data,
      [field]: value,
    });
  };

  const onPhaseChange = (index, value) => {
    onChange({
      ...data,
      phases: updatePhaseAt(phases, index, value),
    });
  };

  const onPhaseAdd = () => {
    onChange({
      ...data,
      phases: [
        ...phases,
        {
          phase: 'brew',
          name: 'New Phase',
          pump: enabled ? { target: 'flow', flow: 0, pressure: 0 } : 100,
          valve: 1,
          duration: 0,
          transition: {
            type: 'instant',
            duration: 0,
            adaptive: true,
            target: 'time',
          },
          targets: [],
        },
      ],
    });
    setCurrentPhaseIndex(phases.length);
  };

  const onPhaseRemove = index => {
    onChange({
      ...data,
      phases: removePhaseAt(phases, index),
    });
    const remaining = {};
    for (const [key, draft] of Object.entries(drafts)) {
      const i = Number(key);
      if (i !== index) remaining[i < index ? i : i - 1] = draft;
    }
    setDrafts(remaining);
    setCurrentPhaseIndex(0);
  };

  const currentPhase = phases[currentPhaseIndex];

  const editProgram = text => {
    let program;
    let invalid = false;
    if (text.trim()) {
      try {
        program = JSON.parse(text);
        invalid = !validProgram(program);
      } catch {
        invalid = true;
      }
    }
    setDrafts({ ...drafts, [currentPhaseIndex]: { text, invalid } });
    if (!invalid) onPhaseChange(currentPhaseIndex, { ...currentPhase, program });
  };

  return (
    <form
      onSubmit={e => {
        e.preventDefault();
        if (!blocked) onSave(data);
      }}
    >
      <div className='grid grid-cols-1 gap-4 lg:grid-cols-10'>
        <ProfileMainInformation
          data={data}
          onChangeLabel={e => onFieldChange('label', e.target.value)}
          onChangeDescription={e => onFieldChange('description', e.target.value)}
          onChangeTemperature={e => onFieldChange('temperature', e.target.value)}
          onChangeDose={e => onFieldChange('dose', e.target.value)}
          onChangeUtility={e => onFieldChange('utility', !!e.target.checked)}
        />
        <Card sm={10}>
          <fieldset className='grid grid-cols-1 gap-3 md:grid-cols-2'>
            <legend className='mb-2 block text-sm font-medium'>
              <Trans>Adaptive brew control (optional)</Trans>
            </legend>
            <label className='label cursor-pointer justify-start gap-3'>
              <input
                type='checkbox'
                className='checkbox'
                checked={!!data.adaptive?.enabled}
                onChange={e => {
                  const a = data.adaptive || {};
                  onFieldChange('adaptive', {
                    ...a,
                    enabled: e.target.checked,
                    staleSampleMs: a.staleSampleMs || 1500,
                    pausePumpedMl: a.pausePumpedMl || 120,
                    maxShotSeconds: a.maxShotSeconds || 45,
                  });
                }}
              />
              <span>
                <Trans>Enable adaptive control</Trans>
              </span>
            </label>
            <label className='form-control'>
              <span className='label-text'>
                <Trans>Control strategy</Trans>
              </span>
              <select
                className='select select-bordered'
                disabled={!enabled}
                aria-label={t`Control strategy`}
                value={data.adaptive?.mode ?? 'track'}
                onChange={e =>
                  onFieldChange('adaptive', {
                    ...data.adaptive,
                    mode: e.target.value,
                    ...(e.target.value === 'drain' && { targetShotSeconds: 0 }),
                  })
                }
              >
                <option value='track'>
                  <Trans>Track outflow (espresso)</Trans>
                </option>
                <option value='drain'>
                  <Trans>Limit by drainage (gravity)</Trans>
                </option>
              </select>
            </label>
            {enabled && !drain && (
              <>
                <label className='form-control'>
                  <span className='label-text'>
                    <Trans>Target shot time (s, 0 for off)</Trans>
                  </span>
                  <input
                    className='input input-bordered'
                    type='number'
                    min='0'
                    step='any'
                    value={data.adaptive.targetShotSeconds ?? 0}
                    onChange={e =>
                      onFieldChange('adaptive', {
                        ...data.adaptive,
                        targetShotSeconds: Number(e.target.value) || 0,
                      })
                    }
                  />
                </label>
                <p className='self-center text-sm'>
                  {grams > 0 ? (
                    <Trans>Final yield: {Number(grams.toFixed(2))} g.</Trans>
                  ) : (
                    <Trans>Set a final weight or ratio to use timed yield.</Trans>
                  )}{' '}
                  <Trans>
                    Time includes preinfusion. Fast shots slow down. The shot time cap still
                    applies.
                  </Trans>
                </p>
              </>
            )}
            {enabled && drain && (
              <p className='text-sm md:col-span-2'>
                <Trans>
                  Flow is a ceiling. After first drops, the pump follows drainage and remaining
                  retention budget. Set both retention thresholds.
                </Trans>
              </p>
            )}
            {[
              ['maxFlowCorrection', 'Max flow correction (ml/s)', 0, 2, 0.1],
              ['correctionSlewPerSecond', 'Correction slew (ml/s²)', 0, 1, 0.05],
              ['staleSampleMs', 'Scale stale timeout (ms)', 500, 5000, 1],
              ['tailSeconds', 'Prediction tail (s)', 0, 3, 0.1],
              ['pauseRetentionMl', 'Pause retention (ml)', 0, 100, 0.5],
              ['resumeRetentionMl', 'Resume retention (ml)', 0, 100, 0.5],
              ['pausePumpedMl', 'Shot pumped cap (ml)', 1, 500, 1],
              ['maxShotSeconds', 'Shot time cap (s)', 1, 600, 1],
            ]
              .filter(([key]) => !drain || key !== 'maxFlowCorrection')
              .map(([key, label, min, max, step]) => (
                <label key={key} className='form-control'>
                  <span className='label-text'>{label}</span>
                  <input
                    className='input input-bordered'
                    type='number'
                    disabled={!enabled}
                    min={min}
                    max={max}
                    step={step}
                    value={
                      data.adaptive?.[key] ??
                      (key === 'staleSampleMs'
                        ? 1500
                        : key === 'pausePumpedMl'
                          ? 120
                          : key === 'maxShotSeconds'
                            ? 45
                            : 0)
                    }
                    onChange={e =>
                      onFieldChange('adaptive', {
                        ...data.adaptive,
                        [key]: Number(e.target.value) || 0,
                      })
                    }
                  />
                </label>
              ))}
            <label className='label cursor-pointer justify-start gap-3'>
              <input
                type='checkbox'
                className='checkbox'
                checked={!!data.adaptive?.interpolateTemperature}
                onChange={e =>
                  onFieldChange('adaptive', {
                    ...data.adaptive,
                    interpolateTemperature: e.target.checked,
                  })
                }
              />
              <span>
                <Trans>Interpolate temperature during phase ramps</Trans>
              </span>
            </label>
            {problem && (
              <p role='alert' className='text-error md:col-span-2'>
                {problem}
              </p>
            )}
            <p className='text-xs opacity-70 md:col-span-2'>
              <Trans>
                Scale-derived estimates are used only while fresh. Invalid settings are rejected by
                firmware.
              </Trans>
            </p>
          </fieldset>
        </Card>

        <Card sm={10}>
          <ExtendedProfileChart
            data={{ ...data, phases }}
            selectedPhase={currentPhaseIndex}
            className='max-h-72 w-full'
            onPhaseClick={setCurrentPhaseIndex}
          />
        </Card>
        <Card sm={10}>
          <div className='card-header flex items-center gap-4'>
            <h2 className='card-title flex-grow text-lg sm:text-xl'>
              <Trans>Phases</Trans>
            </h2>
            <h5 className='card-subtitle text-sm sm:text-base'>
              {phases.length > 0 ? `${currentPhaseIndex + 1} / ${phases.length}` : '0 / 0'}
            </h5>
            <div>
              <div className='join' role='group' aria-label={t`Phase navigation`}>
                <button
                  type='button'
                  className={`join-item btn btn-outline max-sm:btn-sm`}
                  aria-label={t`Previous`}
                  disabled={currentPhaseIndex === 0}
                  onClick={() => setCurrentPhaseIndex(currentPhaseIndex - 1)}
                >
                  <FontAwesomeIcon icon={faChevronLeft} />
                </button>
                <button
                  type='button'
                  className={`join-item btn btn-outline max-sm:btn-sm`}
                  aria-label={t`Next`}
                  disabled={phases.length === 0 || currentPhaseIndex === phases.length - 1}
                  onClick={() => setCurrentPhaseIndex(currentPhaseIndex + 1)}
                >
                  <FontAwesomeIcon icon={faChevronRight} />
                </button>
              </div>
            </div>
            <button
              type='button'
              className={`join-item btn btn-outline max-sm:btn-sm`}
              aria-label={t`Add phase`}
              onClick={() => onPhaseAdd()}
            >
              <FontAwesomeIcon icon={faPlus} />
            </button>
            <button
              type='button'
              className={`join-item btn btn-outline text-error max-sm:btn-sm`}
              aria-label={t`Remove phase`}
              disabled={phases.length === 0}
              onClick={() => onPhaseRemove(currentPhaseIndex)}
            >
              <FontAwesomeIcon icon={faTrashCan} />
            </button>
          </div>
          <div className='space-y-4' role='group' aria-label={t`Brew phases configuration`}>
            {currentPhase ? (
              <ExtendedPhase
                phase={currentPhase}
                index={currentPhaseIndex}
                onChange={phase => onPhaseChange(currentPhaseIndex, phase)}
                onRemove={() => onPhaseRemove(currentPhaseIndex)}
                pressureAvailable={pressureAvailable}
              />
            ) : (
              <p className='text-base-content/60 text-sm'>
                <Trans>No phases yet. Add a phase to configure brewing.</Trans>
              </p>
            )}
          </div>
          {currentPhase && (enabled || currentPhase.program || drafts[currentPhaseIndex]) && (
            <fieldset className='mt-3 grid gap-2 rounded border p-3'>
              <label className='text-sm font-medium' htmlFor='phase-program'>
                <Trans>Phase program (JSON, optional)</Trans>
              </label>
              <p className='text-xs opacity-75'>
                <Trans>
                  Lower flow, pressureLimit or temperature, or set exitWhen. Blank removes the
                  program. Only active during adaptive control.
                </Trans>
              </p>
              <textarea
                id='phase-program'
                className='textarea textarea-bordered w-full font-mono text-sm'
                rows={5}
                spellcheck={false}
                value={
                  drafts[currentPhaseIndex]?.text ??
                  (currentPhase.program ? JSON.stringify(currentPhase.program) : '')
                }
                placeholder={'{"flow":["min","baseFlow",["+", "outflow", 0.25]]}'}
                onInput={e => editProgram(e.currentTarget.value)}
                aria-invalid={!!drafts[currentPhaseIndex]?.invalid}
              />
              {invalidIndex !== undefined && (
                <p role='alert' className='text-error'>
                  <Trans>
                    Invalid program in phase {Number(invalidIndex) + 1}. Check JSON, names and
                    arguments (4 operator levels, 31 nodes per expression).
                  </Trans>
                </p>
              )}
              <details className='text-xs'>
                <summary className='cursor-pointer'>
                  <Trans>Variables and operators</Trans>
                </summary>
                <p className='mt-2 font-mono'>
                  baseFlow, pressureLimit, temperature, outflow, pumpFlow, pressure, weight, pumped,
                  retention, phaseWeight, phasePumped, phaseSeconds, shotSeconds, firstDrop,
                  targetWeight, targetShotSeconds
                </p>
                <p className='mt-2 font-mono'>
                  {'["if", condition, yes, no]  ·  [op, a, b]  ·  + - * min max < >'}
                </p>
              </details>
            </fieldset>
          )}
        </Card>
      </div>

      <div className='pt-4 lg:col-span-10'>
        <div className='flex flex-col gap-2 sm:flex-row'>
          <a href='/profiles' className='btn btn-outline'>
            <Trans>Back</Trans>
          </a>
          <button
            type='submit'
            className='btn btn-primary gap-2'
            disabled={saving || blocked || phases.length === 0}
            aria-label={saving ? t`Saving profile...` : t`Save profile`}
          >
            <span>
              <Trans>Save</Trans>
            </span>
            {saving && <Spinner size={4} />}
          </button>
        </div>
      </div>
    </form>
  );
}
