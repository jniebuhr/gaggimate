import { useCallback, useContext, useEffect, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext, machine } from '../../../services/ApiService.js';
import { downloadJson } from '../../../utils/download.js';
import { SystemTabSkeleton } from '../../../components/skeletons/SettingsSkeletons.jsx';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faCheck } from '@fortawesome/free-solid-svg-icons/faCheck';
import { faCaretRight } from '@fortawesome/free-solid-svg-icons/faCaretRight';
import { Spinner } from '../../../components/Spinner.jsx';
import Section from '../../../components/Card.jsx';
import { ToggleField } from '../../../components/SettingsFormField.jsx';
import { requestSettings } from '../../../utils/settingsRequest.js';
import { PatchNotes } from '../PatchNotes.jsx';

const imageUrlToBase64 = async blob => {
  return new Promise((onSuccess, onError) => {
    try {
      const reader = new FileReader();
      reader.onload = function () {
        onSuccess(this.result);
      };
      reader.onerror = function () {
        onError(new Error('FileReader failed to read image blob.'));
      };
      reader.readAsDataURL(blob);
    } catch (e) {
      onError(e instanceof Error ? e : new Error(String(e)));
    }
  });
};

const formatUptime = seconds => {
  if (seconds === undefined || seconds === null) return '—';
  const total = Math.max(0, Math.floor(seconds));
  const days = Math.floor(total / 86400);
  const hours = Math.floor((total % 86400) / 3600);
  const minutes = Math.floor((total % 3600) / 60);
  const parts = [];
  if (days) parts.push(`${days}d`);
  if (hours || days) parts.push(`${hours}h`);
  if (minutes || hours || days) parts.push(`${minutes}m`);
  parts.push(`${total % 60}s`);
  return parts.join(' ');
};

const RESET_REASONS = {
  0: 'Unknown',
  1: 'Power-on',
  2: 'External pin',
  3: 'Software restart',
  4: 'Panic / exception',
  5: 'Interrupt watchdog',
  6: 'Task watchdog',
  7: 'Other watchdog',
  8: 'Deep-sleep wake',
  9: 'Brownout (power dip)',
  10: 'SDIO',
};

const getRssiStatusClass = rssi => {
  if (rssi < -90) return 'status-error';
  if (rssi < -80) return 'status-warning';
  return 'status-success';
};

// A wire has no signal strength to grade; only BLE can be weak.
const getLinkStatusClass = (link, rssi) => {
  if (link === 'none') return 'status-error';
  return link === 'ble' ? getRssiStatusClass(rssi) : 'status-success';
};

function OtaProgressView({ phase, progress, headless }) {
  const { t } = useLingui();
  const finished = phase === 4;
  const failed = phase === 5;
  const unconfirmed = phase === 6;
  const getOtaPhaseText = p => {
    switch (p) {
      case 1:
        return headless ? t`Updating Headless firmware` : t`Updating Display firmware`;
      case 2:
        return headless ? t`Updating Headless filesystem` : t`Updating Display filesystem`;
      case 3:
        return t`Updating controller firmware`;
      case 5:
        return t`Update failed`;
      case 6:
        return t`Update result unconfirmed`;
      default:
        return t`Finished`;
    }
  };

  return (
    <div className='flex flex-col items-center gap-4 py-12'>
      {!failed && !unconfirmed && <Spinner size={8} />}
      <span className='text-base-content text-xl font-medium'>{getOtaPhaseText(phase)}</span>
      {failed ? (
        <span role='alert' className='text-base-content/70 max-w-md text-center'>
          <Trans>
            The update could not be completed and the device kept its current firmware. Check the
            network connection and start the update again.
          </Trans>
        </span>
      ) : unconfirmed ? (
        <span role='alert' className='text-base-content/70 max-w-md text-center'>
          <Trans>
            The controller rebooted before the display received final confirmation. Reconnect and
            check the controller version before retrying.
          </Trans>
        </span>
      ) : (
        <span className='text-base-content text-lg font-medium'>{finished ? 100 : progress}%</span>
      )}
      {(finished || failed || unconfirmed) && (
        <a href='/' className='btn btn-primary'>
          <Trans>Back</Trans>
        </a>
      )}
    </div>
  );
}

function StorageAndMemorySection({ formData }) {
  const { t } = useLingui();
  return (
    <Section title={t`Storage & Memory`} className='h-full'>
      <div className='grid grid-cols-1 gap-6'>
        {formData.spiffsTotal !== undefined && (
          <div className='flex flex-col space-y-2'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Storage (LittleFS)</Trans>
            </span>
            <div className='bg-base-300 h-3 w-full overflow-hidden rounded'>
              <div
                className='bg-primary h-full transition-all'
                style={{ width: `${formData.spiffsUsedPct || 0}%` }}
              />
            </div>
            <div className='text-base-content/60 text-xs'>
              {((formData.spiffsUsed || 0) / 1024).toFixed(1)} KB /{' '}
              {(formData.spiffsTotal / 1024).toFixed(1)} KB ({formData.spiffsUsedPct}%)
            </div>
          </div>
        )}

        {formData.sdTotal !== undefined && (
          <div className='flex flex-col space-y-2'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Storage (SD-Card)</Trans>
            </span>
            <div className='bg-base-300 h-3 w-full overflow-hidden rounded'>
              <div
                className='bg-primary h-full transition-all'
                style={{ width: `${formData.sdUsedPct || 0}%` }}
              />
            </div>
            <div className='text-base-content/60 text-xs'>
              {((formData.sdUsed || 0) / 1024 / 1024).toFixed(1)} MB /{' '}
              {(formData.sdTotal / 1024 / 1024).toFixed(1)} MB ({formData.sdUsedPct}%)
            </div>
          </div>
        )}

        {formData.heapTotal !== undefined && (
          <div className='flex flex-col space-y-2'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Free Memory (Heap)</Trans>
            </span>
            <div className='bg-base-300 h-3 w-full overflow-hidden rounded'>
              <div
                className='bg-primary h-full transition-all'
                style={{
                  width: `${formData.heapTotal > 0 ? ((formData.heapTotal - formData.heapFree) / formData.heapTotal) * 100 : 0}%`,
                }}
              />
            </div>
            <div className='text-base-content/60 text-xs'>
              {((formData.heapTotal - formData.heapFree || 0) / 1024).toFixed(1)} kB /{' '}
              {(formData.heapTotal / 1024).toFixed(1)} kB (
              {(formData.heapTotal > 0
                ? ((formData.heapTotal - formData.heapFree) / formData.heapTotal) * 100
                : 0
              ).toFixed(2)}
              %) ({t`Frag:`}{' '}
              {(formData.heapFree > 0
                ? 100 - (formData.heapLargest * 100) / formData.heapFree
                : 0
              ).toFixed(2)}
              %)
            </div>
          </div>
        )}
      </div>
    </Section>
  );
}

function MaintenanceSection({
  downloadSupportData,
  onHistoryRebuild,
  rebuilding,
  rebuilt,
  rebuildProgress,
}) {
  const { t } = useLingui();
  const current = rebuildProgress.current;
  const total = rebuildProgress.total;
  return (
    <Section title={t`Maintenance & Support`} className='h-full'>
      <div className='flex flex-col flex-wrap gap-4 sm:flex-row'>
        <button type='button' className='btn btn-outline btn-sm' onClick={downloadSupportData}>
          <Trans>Download Support Data</Trans>
        </button>

        <a href='/setup' className='btn btn-outline btn-sm'>
          <Trans>Run Setup Wizard</Trans>
        </a>

        <button
          type='button'
          className='btn btn-outline btn-sm'
          onClick={onHistoryRebuild}
          disabled={rebuilding}
        >
          <Trans>Rebuild Shot History</Trans>
          {rebuilding && (
            <>
              <Spinner size={4} className='ml-2' />
              {rebuildProgress.total > 0 && (
                <span className='ml-2 text-xs'>
                  {rebuildProgress.current}/{rebuildProgress.total}
                </span>
              )}
            </>
          )}
          {rebuilt && (
            <span className='text-success ml-2'>
              <FontAwesomeIcon icon={faCheck} />
            </span>
          )}
        </button>
      </div>

      {rebuilding && (
        <div className='mt-4 max-w-md'>
          <div className='text-base-content/70 mb-1 text-xs'>
            {rebuildProgress.status === 'starting' ||
            rebuildProgress.status === 'scanning' ||
            rebuildProgress.total === 0
              ? t`Scanning shot history files...`
              : t`Processing shot history files (${current}/${total})`}
          </div>
          <div className='bg-base-300 h-2 w-full overflow-hidden rounded'>
            <div
              className={`h-full transition-all duration-300 ${
                rebuildProgress.total === 0 ? 'bg-primary animate-pulse' : 'bg-primary'
              }`}
              style={{
                width:
                  rebuildProgress.total > 0
                    ? `${(rebuildProgress.current / rebuildProgress.total) * 100}%`
                    : '30%',
              }}
            />
          </div>
        </div>
      )}
    </Section>
  );
}

export function SystemTab({ localOtaEnabled = false, onLocalOtaSaved }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [isLoading, setIsLoading] = useState(true);
  const [submitting, setSubmitting] = useState(false);
  const [savingLocalOta, setSavingLocalOta] = useState(false);
  const [localOtaComponent, setLocalOtaComponent] = useState('controller');
  const [localOtaFile, setLocalOtaFile] = useState(null);
  const [localOtaUploading, setLocalOtaUploading] = useState(false);
  const [localOtaFeedback, setLocalOtaFeedback] = useState(null);
  const localOtaInputRef = useRef(null);
  const [formData, setFormData] = useState({});
  const [phase, setPhase] = useState(0);
  const [progress, setProgress] = useState(0);
  const status = machine.value.status;
  const uptime = status.displayUptime ?? formData.displayUptime;
  const ipAddress = status.displayIPAddress ?? formData.displayIPAddress;
  const apAddress = status.displayAPAddress ?? formData.displayAPAddress;
  const rssi = status.rssi;
  // Firmware without the link field only ever talks BLE.
  const controllerLink = status.controllerLink ?? 'ble';
  const lat = status.lat;
  const rtx = status.rtx;
  const headless = !!machine.value.capabilities.headless;

  const downloadSupportData = useCallback(async () => {
    try {
      const settingsResponse = await fetch(`/api/settings`);
      const data = await settingsResponse.json();
      delete data.wifiPassword;
      delete data.haPassword;
      const coredumpBlob = await fetch(`/api/core-dump`).then(r => r.blob());
      let coredump = await imageUrlToBase64(coredumpBlob);
      coredump = coredump.substring(coredump.indexOf('base64,') + 7);
      const supportFile = {
        settings: data,
        versions: formData,
        coredump,
      };
      const ts = Date.now();
      downloadJson(supportFile, `support-${ts}.dat`);
    } catch (e) {
      console.error('Error downloading support data:', e);
    }
  }, [formData]);

  useEffect(() => {
    const listenerId = apiService.on('res:ota-settings', msg => {
      setFormData(msg);
      setIsLoading(false);
      setSubmitting(false);
    });
    return () => {
      apiService.off('res:ota-settings', listenerId);
    };
  }, [apiService]);

  useEffect(() => {
    const listenerId = apiService.on('evt:ota-progress', msg => {
      setProgress(msg.progress);
      setPhase(msg.phase);
    });
    return () => {
      apiService.off('evt:ota-progress', listenerId);
    };
  }, [apiService]);

  useEffect(() => {
    const listenerId = apiService.on('evt:history-rebuild-progress', msg => {
      setRebuildProgress({
        total: msg.total || 0,
        current: msg.current || 0,
        status: msg.status || '',
      });

      if (msg.status === 'completed' || msg.status === 'error') {
        setRebuilding(false);
        setRebuilt(msg.status === 'completed');
      }
    });
    return () => {
      apiService.off('evt:history-rebuild-progress', listenerId);
    };
  }, [apiService]);

  useEffect(() => {
    setTimeout(() => {
      apiService.send({ tp: 'req:ota-settings' });
    }, 500);
  }, [apiService]);

  useEffect(() => {
    if (!localOtaEnabled) {
      setLocalOtaFile(null);
      if (localOtaInputRef.current) localOtaInputRef.current.value = '';
    }
  }, [localOtaEnabled]);

  const formRef = useRef();

  const onSubmit = useCallback(
    async e => {
      e.preventDefault();
      setSubmitting(true);
      const form = formRef.current;
      const data = new FormData(form);
      apiService.send({ tp: 'req:ota-settings', update: true, channel: data.get('channel') });
    },
    [apiService],
  );

  const onUpdate = useCallback(
    component => {
      apiService.send({ tp: 'req:ota-start', cp: component });
    },
    [apiService],
  );

  const onToggleLocalOta = useCallback(async () => {
    if (savingLocalOta || localOtaUploading) return;
    const next = !localOtaEnabled;
    setSavingLocalOta(true);
    setLocalOtaFeedback(null);
    try {
      const body = new FormData();
      body.set('localOtaEnabled', next ? '1' : '0');
      let data = await requestSettings({ method: 'POST', body });
      if (data.localOtaPendingConfirmation) {
        setLocalOtaFeedback({
          error: false,
          message: t`Confirm enabling local firmware uploads on the device display.`,
        });
        const deadline = Date.now() + 60000;
        let confirmed = null;
        while (Date.now() < deadline) {
          await new Promise(resolve => setTimeout(resolve, 1000));
          const current = await requestSettings({ method: 'GET' });
          if (current.localOtaEnabled) {
            confirmed = current;
            setLocalOtaFeedback(null);
            break;
          }
          if (!current.localOtaPendingConfirmation) break;
        }
        if (!confirmed) {
          const current = await requestSettings({ method: 'GET' });
          if (current.localOtaEnabled) {
            data = current;
            setLocalOtaFeedback(null);
          } else if (current.localOtaPendingConfirmation) {
            const cancelBody = new FormData();
            cancelBody.set('localOtaEnabled', '0');
            const cancelled = await requestSettings({ method: 'POST', body: cancelBody });
            if (cancelled.localOtaPendingConfirmation) {
              throw new Error(t`Could not cancel pending local firmware upload confirmation.`);
            }
            data = cancelled;
            setLocalOtaFeedback({
              error: true,
              message: t`Local firmware upload enable confirmation timed out and was cancelled.`,
            });
          } else {
            throw new Error(t`Local firmware upload enable confirmation was cancelled or timed out.`);
          }
        } else {
          data = confirmed;
        }
      }
      if (!data.localOtaEnabled) {
        setLocalOtaFile(null);
        if (localOtaInputRef.current) localOtaInputRef.current.value = '';
      }
      onLocalOtaSaved?.('localOtaEnabled', !!data.localOtaEnabled, data);
    } catch (error) {
      setLocalOtaFeedback({ error: true, message: error.message });
    } finally {
      setSavingLocalOta(false);
    }
  }, [localOtaEnabled, localOtaUploading, onLocalOtaSaved, savingLocalOta, t]);

  const onLocalOtaUpload = useCallback(
    async e => {
      e.preventDefault();
      if (!localOtaFile || localOtaUploading) return;
      setLocalOtaUploading(true);
      setLocalOtaFeedback(null);
      try {
        const response = await fetch(
          `/api/ota/upload?cp=${encodeURIComponent(localOtaComponent)}`,
          {
            method: 'POST',
            headers: { 'Content-Type': 'application/octet-stream' },
            body: localOtaFile,
          },
        );
        const data = await response.json().catch(() => ({}));
        if (!response.ok) {
          throw new Error(data.error || t`Firmware upload failed (${response.status})`);
        }
        setLocalOtaFile(null);
        if (localOtaInputRef.current) localOtaInputRef.current.value = '';
        if (data.status === 'awaiting_confirmation') {
          setLocalOtaFeedback({
            error: false,
            message:
              localOtaComponent === 'display'
                ? headless
                  ? t`Headless firmware staged. Confirm on the device display to flash.`
                  : t`Display firmware staged. Confirm on the device display to flash.`
                : t`Controller firmware staged. Confirm on the device display to flash.`,
          });
        } else if (localOtaComponent === 'display') {
          setLocalOtaFeedback({
            error: false,
            message: headless
              ? t`Headless firmware uploaded. Device is restarting...`
              : t`Display firmware uploaded. Device is restarting...`,
          });
        } else {
          setLocalOtaFeedback({
            error: false,
            message: t`Controller firmware staged. Flashing over controller link...`,
          });
        }
      } catch (error) {
        setLocalOtaFeedback({ error: true, message: error.message });
      } finally {
        setLocalOtaUploading(false);
      }
    },
    [headless, localOtaComponent, localOtaFile, localOtaUploading, t],
  );

  const [rebuilding, setRebuilding] = useState(false);
  const [rebuilt, setRebuilt] = useState(false);
  const [rebuildProgress, setRebuildProgress] = useState({ total: 0, current: 0, status: '' });

  const onHistoryRebuild = useCallback(async () => {
    setRebuilt(false);
    setRebuilding(true);
    setRebuildProgress({ total: 0, current: 0, status: 'starting' });
    apiService.send({ tp: 'req:history:rebuild' });
  }, [apiService]);

  if (phase > 0) {
    return <OtaProgressView phase={phase} progress={progress} headless={headless} />;
  }

  if (isLoading) {
    return <SystemTabSkeleton />;
  }

  return (
    <div className='space-y-4 sm:space-y-6 lg:grid lg:grid-cols-2 lg:gap-4'>
      {/* Firmware updates channel */}
      <Section title={t`System Version & Updates`} className='h-full'>
        <form ref={formRef} onSubmit={onSubmit} className='space-y-4'>
          <div className='form-control max-w-md'>
            <label htmlFor='channel' className='mb-2 block text-sm font-medium'>
              <Trans>Update Channel</Trans>
            </label>
            <div className='mb-2 flex w-full items-center gap-2'>
              <select id='channel' name='channel' className='select select-bordered grow'>
                <option value='latest' selected={formData.channel === 'latest'}>
                  {t({ message: 'Stable', context: 'update channel' })}
                </option>
                <option value='nightly' selected={formData.channel === 'nightly'}>
                  {t({ message: 'Nightly', context: 'update channel' })}
                </option>
              </select>
              <button type='submit' className='btn btn-secondary' disabled={submitting}>
                <Trans>Save Channel & Refresh</Trans>
              </button>
            </div>
          </div>
        </form>

        <div className='border-base-content/5 mt-6 grid grid-cols-1 gap-6 border-t pt-6 md:grid-cols-2'>
          <div className='flex flex-col space-y-1'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Hardware</Trans>
            </span>
            <span className='text-base-content font-semibold'>{formData.hardware}</span>
          </div>

          <div className='flex flex-col space-y-1'>
            <span className='text-base-content/70 text-sm font-medium'>Display Uptime</span>
            <span className='text-base-content font-semibold'>{formatUptime(uptime)}</span>
            {formData.displayResetReason !== undefined && (
              <span className='text-base-content/60 text-xs'>
                Last reset:{' '}
                {RESET_REASONS[formData.displayResetReason] ??
                  `Code ${formData.displayResetReason}`}
              </span>
            )}
          </div>
          <div className='flex flex-col space-y-1'>
            <span className='text-base-content/70 text-sm font-medium'>Display IP Address</span>
            <span className='text-base-content font-semibold'>
              {ipAddress || 'Wi-Fi disconnected'}
            </span>
            {apAddress && (
              <span className='text-base-content/60 text-xs'>Access point: {apAddress}</span>
            )}
          </div>

          <div className='flex flex-col space-y-1'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Controller Connection</Trans>
            </span>
            <span className='text-base-content flex items-center gap-2 font-semibold'>
              {controllerLink === 'uart' && (
                <Trans>
                  UART (Roundtrip: {lat} ms, Resends: {rtx})
                </Trans>
              )}
              {controllerLink === 'ble' && (
                <Trans>
                  Bluetooth, {rssi}dB (Roundtrip: {lat} ms, Resends: {rtx})
                </Trans>
              )}
              {controllerLink === 'none' && <Trans>Not connected</Trans>}
              <span
                className={`indicator-item status ${getLinkStatusClass(controllerLink, rssi)}`}
              />
            </span>
          </div>

          <div className='flex flex-col space-y-2'>
            <span className='text-base-content/70 text-sm font-medium'>
              <Trans>Controller Version</Trans>
            </span>
            <div className='flex flex-wrap items-center gap-2'>
              <span className='text-base-content font-semibold break-all'>
                {formData.controllerVersion}
              </span>
              {formData.controllerUpdateAvailable && (
                <>
                  <FontAwesomeIcon icon={faCaretRight} className='text-primary' />
                  <span className='text-primary text-sm font-bold'>{formData.latestVersion}</span>
                </>
              )}
            </div>
          </div>

          <div className='flex flex-col space-y-2'>
            <span className='text-base-content/70 text-sm font-medium'>
              {headless ? <Trans>Headless Version</Trans> : <Trans>Display Version</Trans>}
            </span>
            <div className='flex flex-wrap items-center gap-2'>
              <span className='text-base-content font-semibold break-all'>
                {formData.displayVersion}
              </span>
              {formData.displayUpdateAvailable && (
                <>
                  <FontAwesomeIcon icon={faCaretRight} className='text-primary' />
                  <span className='text-primary text-sm font-bold'>{formData.latestVersion}</span>
                </>
              )}
            </div>
          </div>
          {/* Own grid row, so the update buttons below stay on one line */}
          <div className='flex md:col-span-2'>
            <PatchNotes
              channel={formData.channel}
              // shortcut: when both are behind, the display wins even if the controller is older; both share one build.
              installedVersion={
                formData.displayUpdateAvailable || !formData.controllerUpdateAvailable
                  ? formData.displayVersion
                  : formData.controllerVersion
              }
              latestVersion={formData.latestVersion}
            />
          </div>
          <button
            type='button'
            className='btn btn-secondary btn-sm'
            disabled={!formData.controllerUpdateAvailable || submitting}
            onClick={() => onUpdate('controller')}
          >
            <Trans>Update Controller</Trans>
          </button>
          <button
            type='button'
            className='btn btn-secondary btn-sm'
            disabled={!formData.displayUpdateAvailable || submitting}
            onClick={() => onUpdate('display')}
          >
            {headless ? <Trans>Update Headless</Trans> : <Trans>Update Display</Trans>}
          </button>
          <div className='flex flex-col space-y-2 md:col-span-2'>
            <button
              type='button'
              className='btn btn-secondary btn-sm flex-auto'
              disabled={
                (!formData.controllerUpdateAvailable && !formData.displayUpdateAvailable) ||
                submitting
              }
              onClick={() => onUpdate('both')}
            >
              <Trans>Update both</Trans>
            </button>
          </div>
        </div>

        <div className='border-base-content/5 mt-6 space-y-4 border-t pt-6'>
          <ToggleField
            label={t`Allow local firmware uploads`}
            htmlFor='localOtaEnabled'
            checked={localOtaEnabled}
            onChange={onToggleLocalOta}
            helpText={t`Allows flashing custom firmware binaries over your local network via POST /api/ota/upload. Off by default.`}
          />

          {localOtaEnabled && (
            <form onSubmit={onLocalOtaUpload} className='space-y-3'>
              <div className='grid grid-cols-1 gap-3 sm:grid-cols-2'>
                <select
                  aria-label={t`Firmware target`}
                  className='select select-bordered select-sm w-full'
                  value={localOtaComponent}
                  onChange={e => setLocalOtaComponent(e.currentTarget.value)}
                  disabled={localOtaUploading}
                >
                  <option value='controller'>{t`Controller (board-firmware.bin)`}</option>
                  <option value='display'>
                    {headless ? t`Headless (firmware.bin)` : t`Display (display-firmware.bin)`}
                  </option>
                </select>
                <input
                  ref={localOtaInputRef}
                  type='file'
                  accept='.bin,application/octet-stream'
                  className='file-input file-input-bordered file-input-sm w-full'
                  onChange={e => setLocalOtaFile(e.currentTarget.files?.[0] ?? null)}
                  disabled={localOtaUploading}
                />
              </div>
              <button
                type='submit'
                className='btn btn-outline btn-sm'
                disabled={!localOtaFile || localOtaUploading || submitting}
              >
                {localOtaUploading ? (
                  <>
                    <Spinner size={4} className='mr-2' />
                    <Trans>Uploading...</Trans>
                  </>
                ) : (
                  <Trans>Upload &amp; Flash Firmware</Trans>
                )}
              </button>
            </form>
          )}

          {localOtaFeedback && (
            <div
              role='alert'
              className={`alert text-sm ${localOtaFeedback.error ? 'alert-error' : 'alert-info'}`}
            >
              <span>{localOtaFeedback.message}</span>
            </div>
          )}
        </div>

        <div className='alert alert-warning mt-6'>
          <span>
            <Trans>
              Make sure to backup your profiles from the profiles screen before updating the
              display.
            </Trans>
          </span>
        </div>
      </Section>

      <StorageAndMemorySection formData={formData} />

      <MaintenanceSection
        downloadSupportData={downloadSupportData}
        onHistoryRebuild={onHistoryRebuild}
        rebuilding={rebuilding}
        rebuilt={rebuilt}
        rebuildProgress={rebuildProgress}
      />
    </div>
  );
}
