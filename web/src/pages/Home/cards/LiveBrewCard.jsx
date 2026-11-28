import PropTypes from 'prop-types';
import { useEffect, useState } from 'preact/hooks';
import { Trans } from '@lingui/react/macro';
import { clampLiveBrewSetpoint } from '../../../utils/liveBrew.js';

const PRESETS = [
  { label: 'Pause', pressure: 0 },
  { label: 'Preinfuse', pressure: 2 },
  { label: '6 bar', pressure: 6 },
  { label: '9 bar', pressure: 9 },
];

export function LiveBrewCard({ active, limits, currentPressure, currentFlow, targetPressure, start, stop, setPressure }) {
  const [pressure, setPressureValue] = useState(targetPressure ?? limits.minPressure);
  const [armed, setArmed] = useState(active);

  useEffect(() => {
    if (Number.isFinite(targetPressure)) setPressureValue(targetPressure);
  }, [targetPressure]);

  useEffect(() => {
    setArmed(active);
  }, [active]);

  const boundedPressure = value => clampLiveBrewSetpoint(value, limits.minPressure, limits.maxPressure);
  const adjustPressure = value => {
    const next = boundedPressure(Number(value));
    if (next === null) return;
    setPressureValue(next);
    // The first deliberate adjustment both arms and starts the shot. Entering
    // Brew mode alone never calls start().
    if (active) setPressure(next);
    else if (!armed) {
      setArmed(true);
      start(next);
    }
  };

  return (
    <section className='border-warning/40 bg-warning/10 rounded-xl border p-3' aria-label='Live Brew manual pressure control'>
      <div className='mb-2 flex items-center justify-between gap-2'>
        <h2 className='text-warning text-xs font-semibold tracking-wide uppercase'>
          <Trans>Live Brew · manual pressure</Trans>
        </h2>
        <span className={`badge badge-sm ${active ? 'badge-success' : armed ? 'badge-info' : 'badge-warning'}`}>
          {active ? <Trans>Running</Trans> : armed ? <Trans>Armed</Trans> : <Trans>Ready — touch to start</Trans>}
        </span>
      </div>
      <p className='mb-3 text-xs'>
        {active ? (
          <Trans>Move the pressure control at any time. Flow is measured telemetry.</Trans>
        ) : (
          <Trans>Adjust pressure or choose a preset to arm the shot. The timer starts on that first action.</Trans>
        )}
      </p>

      <div className='grid grid-cols-[minmax(0,1fr)_6rem] items-center gap-3'>
        <div className='relative flex h-64 min-h-52 items-center justify-center'>
          <div className='absolute inset-y-2 left-0 flex flex-col justify-between text-[10px] opacity-70'>
            <span>{limits.maxPressure.toFixed(0)} bar</span>
            <span>{((limits.maxPressure + limits.minPressure) / 2).toFixed(0)} bar</span>
            <span>{limits.minPressure.toFixed(0)} bar</span>
          </div>
          <input
            aria-label='Target pressure'
            className='range range-warning h-12 w-56 -rotate-90'
            type='range'
            min={limits.minPressure}
            max={limits.maxPressure}
            step='0.1'
            value={pressure}
            onInput={event => adjustPressure(event.currentTarget.value)}
          />
        </div>
        <div className='text-right'>
          <div className='text-[10px] uppercase opacity-70'><Trans>Target</Trans></div>
          <div className='text-warning text-3xl font-bold tabular-nums'>{pressure.toFixed(1)}</div>
          <div className='text-xs'><Trans>bar</Trans></div>
          <div className='mt-5 text-[10px] uppercase opacity-70'><Trans>Current</Trans></div>
          <div className='text-2xl font-semibold tabular-nums'>{(currentPressure ?? 0).toFixed(1)}</div>
          <div className='text-xs'><Trans>bar</Trans></div>
        </div>
      </div>

      <div className='mt-2 rounded-lg bg-base-100/50 p-2 text-center'>
        <div className='text-[10px] uppercase opacity-70'><Trans>Measured flow</Trans></div>
        <div className='text-xl font-semibold tabular-nums'>{(currentFlow ?? 0).toFixed(1)} <span className='text-xs font-normal'><Trans>ml/s</Trans></span></div>
      </div>

      <div className='mt-3 grid grid-cols-4 gap-1'>
        {PRESETS.map(preset => (
          <button
            key={preset.label}
            type='button'
            className='btn btn-outline btn-xs'
            onClick={() => adjustPressure(preset.pressure)}
          >
            {preset.label === 'Pause' ? <Trans>Pause</Trans> : preset.label === 'Preinfuse' ? <Trans>Preinfuse</Trans> : preset.label}
          </button>
        ))}
      </div>
      <button type='button' className='btn btn-error mt-2 w-full' onClick={stop}>
        <Trans>Stop Live Brew</Trans>
      </button>
    </section>
  );
}

LiveBrewCard.propTypes = {
  active: PropTypes.bool.isRequired,
  limits: PropTypes.shape({ minPressure: PropTypes.number.isRequired, maxPressure: PropTypes.number.isRequired }).isRequired,
  currentPressure: PropTypes.number,
  currentFlow: PropTypes.number,
  targetPressure: PropTypes.number,
  start: PropTypes.func.isRequired,
  stop: PropTypes.func.isRequired,
  setPressure: PropTypes.func.isRequired,
};
