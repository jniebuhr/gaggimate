import { useContext, useEffect, useState } from 'preact/hooks';
import { ApiServiceContext, machine } from '../../../services/ApiService.js';
import PropTypes from 'prop-types';
import { Trans, useLingui } from '@lingui/react/macro';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faRectangleList } from '@fortawesome/free-solid-svg-icons/faRectangleList';
import { faCheck } from '@fortawesome/free-solid-svg-icons/faCheck';
import { ProcessProfileChart } from '../../../components/ProcessProfileChart.jsx';
import { profileChartHeightSignal } from '../../../utils/dashboardManager.js';
import { SkeletonBlock } from '../../../components/SkeletonBlock.jsx';
import { deviceImageToCanvas, fetchProfileImage } from '../../../utils/profileImage.js';
import { fmtElapsed, fmtPhaseTarget, getPhaseLabel } from '../utils.js';
import { parseBinaryIndex, indexToShotList } from '../../ShotHistory/parseBinaryIndex.js';

function ProfilePicture({ src, large = false }) {
  if (!src) return null;
  const size = large
    ? 'size-16 lg:size-20 md:portrait:size-20'
    : 'size-10 lg:size-14 md:portrait:size-14';
  return <img src={src} alt='' className={`${size} shrink-0 rounded-lg object-cover`} />;
}

ProfilePicture.propTypes = {
  src: PropTypes.string,
  large: PropTypes.bool,
};

function ProgressCard({ processInfo, isBrewing, isGrinding, selectedProfile, picture }) {
  const { t } = useLingui();
  const p = processInfo;
  const progress = Math.max(0, Math.min(100, ((p?.pp ?? 0) / (p?.pt || 1)) * 100));
  const phase = getPhaseLabel(p, isGrinding);
  const target = fmtPhaseTarget(p, isGrinding);

  return (
    <div className='card bg-primary/10 border-primary/30 flex flex-col gap-1 rounded-xl border p-3'>
      <div className='flex items-center gap-3'>
        <ProfilePicture src={picture} large />
        <div className='flex min-w-0 flex-1 flex-col gap-1'>
          <div className='text-primary truncate text-[0.65rem] font-semibold tracking-wider uppercase'>
            {isBrewing ? t`Now Brewing` : t`Grinding`} ·{' '}
            {selectedProfile || t({ message: 'Default', context: 'profile' })}
          </div>
          <div className='flex items-baseline justify-between'>
            <div className='flex flex-col gap-0.5'>
              <span className='bg-primary/20 text-primary rounded px-1.5 py-0.5 text-[0.6rem] font-semibold tracking-wider uppercase'>
                {phase}
              </span>
              <span className='text-base-content text-2xl font-bold tabular-nums'>
                {fmtElapsed(p?.e)}
              </span>
            </div>
            {target && (
              <div className='text-right'>
                <div className='text-base-content/50 text-[0.6rem] tracking-wider uppercase'>
                  <Trans context='process'>Target</Trans>
                </div>
                <div className='text-base-content text-lg font-bold tabular-nums'>{target}</div>
              </div>
            )}
          </div>
          <div className='bg-base-content/10 h-1.5 w-full overflow-hidden rounded-full'>
            <div
              className='bg-primary h-full rounded-full transition-all duration-300 ease-out'
              style={{ width: `${progress}%` }}
            />
          </div>
        </div>
      </div>
    </div>
  );
}

ProgressCard.propTypes = {
  processInfo: PropTypes.object,
  isBrewing: PropTypes.bool.isRequired,
  isGrinding: PropTypes.bool.isRequired,
  selectedProfile: PropTypes.string,
  picture: PropTypes.string,
};

function FinishedProcessCard({ processInfo, isBrewing, selectedProfile, picture, stats, weight }) {
  const { t } = useLingui();
  const p = processInfo;
  const weightLabel = weight != null && weight > 0 ? `${weight.toFixed(1)}g` : null;
  const pressureLabel =
    isBrewing && stats?.maxPressure != null ? `${stats.maxPressure.toFixed(1)} bar` : null;
  const flowLabel = isBrewing && stats?.avgFlow != null ? `${stats.avgFlow.toFixed(2)} ml/s` : null;
  const items = [
    weightLabel && { key: 'weight', label: t`Weight`, value: weightLabel },
    pressureLabel && { key: 'pressure', label: t`Pressure`, value: pressureLabel },
    flowLabel && { key: 'flow', label: t`Flow`, value: flowLabel },
  ].filter(Boolean);

  return (
    <div className='card bg-success/10 border-success/30 flex flex-col gap-1 rounded-xl border p-3'>
      <div className='flex items-center gap-3'>
        <ProfilePicture src={picture} large />
        <div className='flex min-h-20.5 min-w-0 flex-1 flex-col justify-center'>
          <div className='text-success flex items-center gap-1.5 text-[0.65rem] font-semibold tracking-wider uppercase'>
            <FontAwesomeIcon icon={faCheck} />
            <span className='truncate'>
              <Trans>Finished</Trans> ·{' '}
              {selectedProfile || t({ message: 'Default', context: 'profile' })}
            </span>
          </div>
          <span className='text-base-content text-2xl font-bold tabular-nums'>
            {fmtElapsed(p?.e)}
          </span>
          {items.length > 0 && (
            <div className='flex gap-2'>
              {items.map(item => (
                <div key={item.key} className='flex-auto whitespace-nowrap'>
                  <div className='text-base-content text-sm font-bold tabular-nums'>
                    {item.value}
                  </div>
                  <div className='text-base-content/50 w-0 min-w-full truncate text-[0.6rem] font-semibold tracking-wider uppercase'>
                    {item.label}
                  </div>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>
    </div>
  );
}

FinishedProcessCard.propTypes = {
  processInfo: PropTypes.object,
  isBrewing: PropTypes.bool.isRequired,
  selectedProfile: PropTypes.string,
  picture: PropTypes.string,
  stats: PropTypes.shape({
    maxPressure: PropTypes.number,
    avgFlow: PropTypes.number,
  }),
  weight: PropTypes.number,
};

export function ProfileCard({
  selectedProfile,
  selectedProfileId,
  processInfo,
  isActive,
  isFinished,
  isBrewing,
  isGrinding,
  inCard = false,
  compact = false,
}) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [profileData, setProfileData] = useState(null);
  const [profileLoading, setProfileLoading] = useState(false);
  const [profileImage, setProfileImage] = useState(null);
  const [finishedStats, setFinishedStats] = useState(null);
  const hasSdCard = !!machine.value.capabilities.sdCard;

  // Always mounted (unlike the finished view itself), so this can't miss the
  // event if it arrives before the next status update flips isFinished true.
  useEffect(() => {
    if (!apiService) return;
    const listenerId = apiService.on('evt:shot-finished-stats', msg => {
      setFinishedStats({
        maxPressure: msg.maxPressure > 0 ? msg.maxPressure : null,
        avgFlow: msg.avgFlow > 0 ? msg.avgFlow : null,
      });
    });
    return () => apiService.off('evt:shot-finished-stats', listenerId);
  }, [apiService]);

  // Clear stale stats the moment a new shot starts, so a missed/dropped
  // websocket message can never leave a previous shot's numbers visible.
  useEffect(() => {
    if (isActive) setFinishedStats(null);
  }, [isActive]);

  // Fallback for a page reload landing directly on an already-finished shot:
  // the live evt:shot-finished-stats event only fires once, at the moment the
  // shot stopped, so a fresh mount never receives it. The recent-shots index
  // always has the same stats for the most recently completed shot.
  useEffect(() => {
    if (!isFinished || !isBrewing || finishedStats !== null) return;
    let cancelled = false;
    fetch('/api/history/recent.bin?limit=1')
      .then(resp => (resp.ok ? resp.arrayBuffer() : null))
      .then(buf => {
        if (cancelled || !buf) return;
        const [latest] = indexToShotList(parseBinaryIndex(buf));
        if (latest) {
          setFinishedStats({ maxPressure: latest.maxPressure, avgFlow: latest.avgFlow });
        }
      })
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [isFinished, isBrewing, finishedStats]);

  useEffect(() => {
    if (!selectedProfileId || !apiService) {
      setProfileData(null);
      return;
    }
    let cancelled = false;
    setProfileLoading(true);
    apiService
      .request({ tp: 'req:profiles:load', id: selectedProfileId })
      .then(res => {
        if (cancelled) return;
        setProfileData(res.profile);
        setProfileLoading(false);
      })
      .catch(() => {
        if (cancelled) return;
        setProfileData(null);
        setProfileLoading(false);
      });
    return () => {
      cancelled = true;
    };
  }, [selectedProfileId, apiService]);

  // Profile pictures only exist on machines with an SD card.
  useEffect(() => {
    if (!hasSdCard || !selectedProfileId) return;
    let cancelled = false;
    fetchProfileImage(selectedProfileId)
      .then(buffer => {
        if (cancelled) return;
        const src = buffer && deviceImageToCanvas(buffer).toDataURL();
        setProfileImage(src ? { id: selectedProfileId, src } : null);
      })
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [selectedProfileId, hasSdCard]);

  const picture = profileImage?.id === selectedProfileId ? profileImage?.src : null;
  const showProgress = (isBrewing || isGrinding) && (isActive || isFinished);

  if (showProgress) {
    if (isFinished) {
      return (
        <FinishedProcessCard
          processInfo={processInfo}
          isBrewing={isBrewing}
          selectedProfile={selectedProfile}
          picture={picture}
          stats={finishedStats}
          weight={machine.value.status?.currentWeight}
        />
      );
    }
    return (
      <ProgressCard
        processInfo={processInfo}
        isBrewing={isBrewing}
        isGrinding={isGrinding}
        selectedProfile={selectedProfile}
        picture={picture}
      />
    );
  }

  const inner = (
    <>
      <div className='flex items-center gap-3'>
        <ProfilePicture src={picture} />
        <div className='flex min-w-0 flex-1 flex-col gap-1'>
          <div className='text-base-content/50 text-[0.6rem] tracking-wider uppercase'>
            <Trans>Profile</Trans>
          </div>
          <div className='flex items-center justify-between gap-2'>
            <span className='text-base-content truncate text-sm font-semibold'>
              {selectedProfile || t({ message: 'Default', context: 'profile' })}
            </span>
            <a href='/profiles'>
              <FontAwesomeIcon
                icon={faRectangleList}
                className='text-base-content/40 shrink-0 text-sm'
              />
            </a>
          </div>
        </div>
      </div>
      {!compact &&
        (profileLoading || (!!selectedProfileId && !profileData) ? (
          <SkeletonBlock
            className='mt-1 w-full rounded-xl'
            style={{ height: `${profileChartHeightSignal.value}px` }}
          />
        ) : profileData ? (
          <ProcessProfileChart
            data={profileData}
            processInfo={processInfo}
            className='mt-1 w-full'
            style={{ height: `${profileChartHeightSignal.value}px` }}
          />
        ) : null)}
    </>
  );

  if (inCard) {
    return <div className='flex h-full flex-col gap-1'>{inner}</div>;
  }

  return <div className='card bg-base-100 flex h-full flex-col gap-1 rounded-xl p-3'>{inner}</div>;
}

ProfileCard.propTypes = {
  selectedProfile: PropTypes.string,
  selectedProfileId: PropTypes.string,
  processInfo: PropTypes.object,
  isActive: PropTypes.bool.isRequired,
  isFinished: PropTypes.bool.isRequired,
  isBrewing: PropTypes.bool.isRequired,
  isGrinding: PropTypes.bool.isRequired,
  inCard: PropTypes.bool,
  compact: PropTypes.bool,
};
