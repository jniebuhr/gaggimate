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
          pump: 100,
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
    setCurrentPhaseIndex(0);
  };

  const currentPhase = phases[currentPhaseIndex];

  return (
    <form
      onSubmit={e => {
        e.preventDefault();
        onSave(data);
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
            <legend className='mb-2 block text-sm font-medium'><Trans>Adaptive brew control (optional)</Trans></legend>
            <label className='label cursor-pointer justify-start gap-3'><input type='checkbox' className='checkbox' checked={!!data.adaptive?.enabled} onChange={e => onFieldChange('adaptive', { ...data.adaptive, enabled: e.target.checked })} /><span><Trans>Enable adaptive control</Trans></span></label>
            {[['maxFlowCorrection', 'Max flow correction (ml/s)', 0, 2, 0.1], ['correctionSlewPerSecond', 'Correction slew (ml/s²)', 0, 1, 0.05], ['staleSampleMs', 'Scale stale timeout (ms)', 500, 5000, 100], ['tailSeconds', 'Prediction tail (s)', 0, 3, 0.1], ['pauseRetentionMl', 'Pause retention (ml)', 0, 100, 0.5], ['resumeRetentionMl', 'Resume retention (ml)', 0, 100, 0.5], ['pausePumpedMl', 'Shot pumped cap (ml)', 1, 500, 1], ['maxShotSeconds', 'Shot time cap (s)', 1, 600, 1]].map(([key, label, min, max, step]) => (
              <label key={key} className='form-control'><span className='label-text'>{label}</span><input className='input input-bordered' type='number' min={min} max={max} step={step} value={data.adaptive?.[key] ?? (key === 'staleSampleMs' ? 1500 : key === 'pausePumpedMl' ? 120 : key === 'maxShotSeconds' ? 45 : 0)} onChange={e => onFieldChange('adaptive', { ...data.adaptive, [key]: Number(e.target.value) || 0 })} /></label>
            ))}
            <label className='label cursor-pointer justify-start gap-3'><input type='checkbox' className='checkbox' checked={!!data.adaptive?.interpolateTemperature} onChange={e => onFieldChange('adaptive', { ...data.adaptive, interpolateTemperature: e.target.checked })} /><span><Trans>Interpolate temperature during phase ramps</Trans></span></label>
            <p className='text-xs opacity-70 md:col-span-2'><Trans>Scale-derived estimates are used only while fresh. Invalid settings are rejected by firmware.</Trans></p>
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
            disabled={saving || phases.length === 0}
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
