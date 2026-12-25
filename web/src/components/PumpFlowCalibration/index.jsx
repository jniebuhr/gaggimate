import { computed } from '@preact/signals';
import { useCallback, useState } from 'preact/hooks';
import { Trans } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import { calibrationBlock } from '../../utils/calibrationRun.js';
import { PHASE } from './constants.js';
import IdleSection from './IdleSection.jsx';
import LogPanel from '../LogPanel.jsx';
import Footer from './Footer.jsx';
import ResultsPanel from './ResultsPanel.jsx';
import { usePumpFlowCalibration } from './usePumpFlowCalibration.js';
import KitchenScaleCalibration from './KitchenScaleCalibration.jsx';

const blocked = computed(calibrationBlock);
// The shot log carries the weight of either scale the machine reads during a shot.
const scaleActive = computed(() =>
  ['bluetooth', 'hardware'].includes(machine.value.status.activeScaleSource),
);
const hardwareScale = computed(() => !!machine.value.capabilities.hardwareScale);

// The water is weighed either by a scale the machine reads during the shot, or by hand on a kitchen scale after each
// run. Both stay mounted, so switching does not interrupt a run.
export default function PumpFlowCalibration({ currentCoeffs, onApplied }) {
  // Follows the scale until the user picks a mode or starts a calibration: the first status may arrive after the page
  // opens, and a run must not be hidden by a scale that connects or drops out.
  const [picked, setPicked] = useState(null);
  const kitchenScale = picked ?? !scaleActive.value;
  // The wizard has the card for itself once it started.
  const [wizardOpen, setWizardOpen] = useState(false);
  const onWizardOpen = useCallback(open => {
    setWizardOpen(open);
    if (open) setPicked(true);
  }, []);
  const scaleButton = (isKitchenScale, label) => (
    <button
      type='button'
      className={`join-item btn btn-sm ${kitchenScale === isKitchenScale ? 'btn-primary' : 'btn-outline'}`}
      aria-pressed={kitchenScale === isKitchenScale}
      onClick={() => setPicked(isKitchenScale)}
    >
      {label}
    </button>
  );
  return (
    <div className='p-4'>
      {!wizardOpen && (
        <div className='join mb-4'>
          {scaleButton(
            false,
            hardwareScale.value ? <Trans>Scale</Trans> : <Trans>Bluetooth scale</Trans>,
          )}
          {scaleButton(true, <Trans>Kitchen scale</Trans>)}
        </div>
      )}
      <div className={kitchenScale ? 'hidden' : ''}>
        <ConnectedScaleCalibration
          currentCoeffs={currentCoeffs}
          onApplied={onApplied}
          onStart={() => setPicked(false)}
        />
      </div>
      <div className={kitchenScale ? '' : 'hidden'}>
        <KitchenScaleCalibration onApplied={onApplied} onOpenChange={onWizardOpen} />
      </div>
    </div>
  );
}

function ConnectedScaleCalibration({ currentCoeffs, onApplied, onStart }) {
  const { phase, logs, results, saving, saved, start, stop, apply, reset } = usePumpFlowCalibration(
    { onApplied },
  );

  return (
    <div>
      {phase === PHASE.IDLE && <IdleSection currentCoeffs={currentCoeffs} />}

      {logs.length > 0 && <LogPanel logs={logs} />}

      {phase === PHASE.DONE && results && <ResultsPanel results={results} />}

      <Footer
        phase={phase}
        saving={saving}
        saved={saved}
        blocked={blocked.value}
        onStart={() => {
          onStart();
          start();
        }}
        onStop={stop}
        onApply={apply}
        onClose={() => reset()}
      />
    </div>
  );
}
