import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faSpinner } from '@fortawesome/free-solid-svg-icons/faSpinner';
import { PrimaryButton, SecondaryButton } from './Buttons.jsx';
import { PHASE } from './constants.js';
import { startBlockText } from '../../utils/calibrationRun.js';
import { Trans, useLingui } from '@lingui/react/macro';

export default function Footer({
  phase,
  saving,
  saved,
  blocked,
  onClose,
  onStart,
  onStop,
  onApply,
}) {
  const { t } = useLingui();
  const startTitle = startBlockText(blocked) ?? undefined;
  return (
    <div className='mt-5 flex flex-wrap items-center justify-end gap-3'>
      {blocked && (phase === PHASE.IDLE || phase === PHASE.ERROR) && (
        <span className='text-warning text-sm'>{startTitle}</span>
      )}
      {phase === PHASE.IDLE && (
        <>
          <SecondaryButton onClick={onClose}>
            <Trans>Cancel</Trans>
          </SecondaryButton>
          <PrimaryButton onClick={onStart} disabled={!!blocked} title={startTitle}>
            <Trans>Start calibration</Trans>
          </PrimaryButton>
        </>
      )}
      {phase === PHASE.RUNNING && (
        <button type='button' className='btn btn-error' onClick={onStop}>
          <Trans>Stop</Trans>
        </button>
      )}
      {(phase === PHASE.RUNNING || phase === PHASE.ANALYZING) && (
        <PrimaryButton disabled>
          <FontAwesomeIcon icon={faSpinner} spin />
          {phase === PHASE.RUNNING ? t`Running shot...` : t`Analyzing...`}
        </PrimaryButton>
      )}
      {phase === PHASE.DONE && !saved && (
        <>
          <SecondaryButton onClick={onClose}>
            <Trans>Discard</Trans>
          </SecondaryButton>
          <PrimaryButton onClick={onApply} disabled={saving}>
            {saving && <FontAwesomeIcon icon={faSpinner} spin />}
            {saving ? t`Saving...` : t`Save to machine`}
          </PrimaryButton>
        </>
      )}
      {phase === PHASE.DONE && saved && (
        <PrimaryButton onClick={onClose}>
          <Trans>Done</Trans>
        </PrimaryButton>
      )}
      {phase === PHASE.ERROR && (
        <>
          <SecondaryButton onClick={onClose}>
            <Trans>Back</Trans>
          </SecondaryButton>
          <PrimaryButton onClick={onStart} disabled={!!blocked} title={startTitle}>
            <Trans>Retry</Trans>
          </PrimaryButton>
        </>
      )}
    </div>
  );
}
