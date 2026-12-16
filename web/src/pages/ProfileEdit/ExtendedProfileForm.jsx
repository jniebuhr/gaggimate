import {
  AdaptiveToggle,
  AdaptiveSettings,
  AdaptivePhaseOptions,
  PhaseProgram,
} from './AdaptiveControls.jsx';
import { adaptiveError, validProgram } from './brewProgram.js';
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

  const [storedDrafts, setDrafts] = useState({});
  const drafts = Object.fromEntries(
    Object.entries(storedDrafts).filter(
      ([index, draft]) => phases[index] && phases[index].program === draft.source,
    ),
  );
  const enabled = !!data.adaptive?.enabled;
  const problem = adaptiveError(data.adaptive, phases, data.dose);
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
    const source = invalid ? currentPhase.program : program;
    setDrafts({ ...drafts, [currentPhaseIndex]: { text, invalid, source } });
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
        >
          <AdaptiveToggle
            settings={data.adaptive}
            onChange={value => onFieldChange('adaptive', value)}
          />
          {!enabled && problem && (
            <p role='alert' className='text-error text-sm'>
              {problem} <Trans>Enable adaptive brew control to edit these settings.</Trans>
            </p>
          )}
        </ProfileMainInformation>
        {enabled && (
          <AdaptiveSettings
            settings={data.adaptive}
            phases={phases}
            dose={data.dose}
            problem={problem}
            onChange={value => onFieldChange('adaptive', value)}
          />
        )}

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
          {enabled && currentPhase && (
            <div className='mt-4 space-y-4' key={currentPhaseIndex}>
              <AdaptivePhaseOptions
                phase={currentPhase}
                settings={data.adaptive}
                onChange={adaptive =>
                  onPhaseChange(currentPhaseIndex, { ...currentPhase, adaptive })
                }
              />
              <PhaseProgram
                phase={currentPhase}
                draft={drafts[currentPhaseIndex]}
                editProgram={editProgram}
              />
            </div>
          )}
          {invalidIndex !== undefined && (
            <p role='alert' className='text-error text-sm'>
              <Trans>
                Invalid program in phase {Number(invalidIndex) + 1}. Check JSON, names and
                arguments.
              </Trans>{' '}
              <button
                type='button'
                className='btn btn-link btn-sm'
                onClick={() => {
                  if (!enabled) onFieldChange('adaptive', { ...data.adaptive, enabled: true });
                  setCurrentPhaseIndex(Number(invalidIndex));
                }}
              >
                <Trans>Edit program</Trans>
              </button>
            </p>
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
