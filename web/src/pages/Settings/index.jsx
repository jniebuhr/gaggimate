import { confirmProfileApply, waitForMachineHardware } from '../../utils/machineProfiles.js';
import { requestSettings } from '../../utils/settingsRequest.js';
import { faFileExport } from '@fortawesome/free-solid-svg-icons/faFileExport';
import { faFileImport } from '@fortawesome/free-solid-svg-icons/faFileImport';
import { faEllipsisVertical } from '@fortawesome/free-solid-svg-icons/faEllipsisVertical';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import {
  useCallback,
  useContext,
  useEffect,
  useLayoutEffect,
  useRef,
  useState,
} from 'preact/hooks';
import { useLocation, useRoute } from 'preact-iso';
import { Plural, Trans, useLingui } from '@lingui/react/macro';
import { t } from '@lingui/core/macro';
import {
  ApiServiceContext,
  machine,
  prefetchSettings,
  updateSettingsCache,
  getCachedSettings,
} from '../../services/ApiService.js';
import {
  getDashboardLayout,
  setDashboardLayout,
  setClock24h,
} from '../../utils/dashboardManager.js';
import { downloadJson } from '../../utils/download.js';
import { validateTankCalibration } from '../../utils/waterLevel.js';
import { getStoredTheme, handleThemeChange } from '../../utils/themeManager.js';

import PageLayout from '../../components/PageLayout.jsx';
import PageHeader from '../../components/PageHeader.jsx';
import { useProfileList } from '../../services/hooks.js';
import TabBar from '../../components/TabBar.jsx';

import lazy from 'preact-iso/lazy';

import { StickyFormFooter } from './StickyFormFooter.jsx';
import {
  GeneralTabSkeleton,
  MachineTabSkeleton,
  PluginsTabSkeleton,
  BluetoothTabSkeleton,
  SystemTabSkeleton,
} from '../../components/skeletons/SettingsSkeletons.jsx';
import { GeneralTab } from './tabs/GeneralTab.jsx';

const LazyMachineTab = lazy(() => import('./tabs/MachineTab.jsx').then(m => m.MachineTab));
const LazyCalibrationTab = lazy(() =>
  import('./tabs/CalibrationTab.jsx').then(m => m.CalibrationTab),
);
const LazyPluginsTab = lazy(() => import('./tabs/PluginsTab.jsx').then(m => m.PluginsTab));
const LazyBluetoothTab = lazy(() => import('./tabs/BluetoothTab.jsx').then(m => m.BluetoothTab));
const LazySystemTab = lazy(() => import('./tabs/SystemTab.jsx').then(m => m.SystemTab));

const loadMachineTab = () => import('./tabs/MachineTab.jsx');
const loadCalibrationTab = () => import('./tabs/CalibrationTab.jsx');
const loadPluginsTab = () => import('./tabs/PluginsTab.jsx');
const loadBluetoothTab = () => import('./tabs/BluetoothTab.jsx');
const loadSystemTab = () => import('./tabs/SystemTab.jsx');

// Icons
import { faSliders } from '@fortawesome/free-solid-svg-icons/faSliders';
import { faTemperatureHalf } from '@fortawesome/free-solid-svg-icons/faTemperatureHalf';
import { faCrosshairs } from '@fortawesome/free-solid-svg-icons/faCrosshairs';
import { faPuzzlePiece } from '@fortawesome/free-solid-svg-icons/faPuzzlePiece';
import { faBluetoothB } from '@fortawesome/free-brands-svg-icons/faBluetoothB';
import { faRotate } from '@fortawesome/free-solid-svg-icons/faRotate';
import { isApp } from '../../app/platform.js';
import {
  buildSubmitFormData,
  changedFields,
  CHECKBOX_KEYS,
  parseAutoWakeupSchedules,
  READ_ONLY_KEYS,
  savedFormState,
  serializeAutoWakeupSchedules,
  splitButtons,
  splitPidString,
  withAutotunePid,
  withEditedKey,
  withLaterEdits,
  withoutGainKeys,
  withSchedules,
} from './settingsForm.js';

// Form-only fields that never come back from GET /api/settings.
const FORM_ONLY_KEYS = [
  'kf',
  'button0',
  'button1',
  'button2',
  'standbyDisplayEnabled',
  'dashboardLayout',
];

const DEFAULT_SCALE_FACTOR_1 = -2500.0;
const DEFAULT_SCALE_FACTOR_2 = 2500.0;
const DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS = 10;
const DEFAULT_HARDWARE_SCALE_FILTER_ALPHA = 0.8;

function transformFetchedSettings(fetchedSettings) {
  if (!fetchedSettings) return {};
  const buttonFields = fetchedSettings.buttonBehavior
    ? splitButtons(fetchedSettings.buttonBehavior)
    : {};
  const settingsWithToggle = {
    ...fetchedSettings,
    ...buttonFields,
    standbyDisplayEnabled:
      fetchedSettings.standbyDisplayEnabled !== undefined
        ? fetchedSettings.standbyDisplayEnabled
        : fetchedSettings.standbyBrightness > 0,
    // Stored locally, never returned by the machine.
    dashboardLayout: getDashboardLayout(),
  };

  const sf1 = Number(fetchedSettings.scaleFactor1);
  const sf2 = Number(fetchedSettings.scaleFactor2);
  settingsWithToggle.scaleFactor1 =
    Number.isFinite(sf1) && Math.abs(sf1) > 0.001 ? sf1 : DEFAULT_SCALE_FACTOR_1;
  settingsWithToggle.scaleFactor2 =
    Number.isFinite(sf2) && Math.abs(sf2) > 0.001 ? sf2 : DEFAULT_SCALE_FACTOR_2;
  const sampleRate = Number(fetchedSettings.hardwareScaleSampleRateSps);
  settingsWithToggle.hardwareScaleSampleRateSps =
    sampleRate === 80 ? 80 : DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS;
  const idleAlpha = Number(fetchedSettings.hardwareScaleIdleAlpha);
  settingsWithToggle.hardwareScaleIdleAlpha =
    Number.isFinite(idleAlpha) && idleAlpha > 0 && idleAlpha <= 1
      ? idleAlpha
      : DEFAULT_HARDWARE_SCALE_FILTER_ALPHA;
  const activeAlpha = Number(fetchedSettings.hardwareScaleActiveAlpha);
  settingsWithToggle.hardwareScaleActiveAlpha =
    Number.isFinite(activeAlpha) && activeAlpha > 0 && activeAlpha <= 1
      ? activeAlpha
      : DEFAULT_HARDWARE_SCALE_FILTER_ALPHA;

  if (fetchedSettings.pid) {
    const split = splitPidString(fetchedSettings.pid);
    settingsWithToggle.pid = split.pid;
    settingsWithToggle.kf = split.kf;
  }
  return settingsWithToggle;
}

function isTruthySetting(value) {
  return value === true || value === 1 || value === '1' || value === 'true' || value === 'on';
}

// Maps a full or partial settings file onto form fields; keys the file lacks stay untouched.
function normalizeImportedSettings(data, knownKeys) {
  if (!data || typeof data !== 'object' || Array.isArray(data)) {
    throw new Error(t`The file does not contain a settings object.`);
  }
  const fields = {};
  const ignored = [];
  for (const [key, value] of Object.entries(data)) {
    if (!knownKeys.has(key) || value === null || typeof value === 'object') {
      ignored.push(key);
    } else {
      fields[key] = CHECKBOX_KEYS.includes(key) ? isTruthySetting(value) : value;
    }
  }
  const count = Object.keys(fields).length;
  // API-shaped files carry "p,i,d,kf" and "b0,b1,b2"; the form edits those as separate fields.
  if (typeof fields.pid === 'string' && fields.pid.split(',').length >= 4) {
    Object.assign(fields, splitPidString(fields.pid));
  }
  if (fields.buttonBehavior && fields.button0 === undefined) {
    Object.assign(fields, splitButtons(String(fields.buttonBehavior)));
  }
  if (fields.standbyBrightness !== undefined && fields.standbyDisplayEnabled === undefined) {
    fields.standbyDisplayEnabled = Number(fields.standbyBrightness) > 0;
  }
  const schedules =
    fields.autowakeupSchedules !== undefined
      ? parseAutoWakeupSchedules(fields.autowakeupSchedules)
      : null;
  return { fields, schedules, ignored, count };
}

export function Settings() {
  const { t } = useLingui();
  const { params } = useRoute();
  const { route } = useLocation();
  const tab = params.tab || 'general';
  const isFormTab = ['general', 'machine', 'plugins'].includes(tab);

  const { profiles } = useProfileList();
  const [submitting, setSubmitting] = useState(false);
  const [smartDoseSaving, setSmartDoseSaving] = useState(false);
  const [formData, setFormData] = useState({});
  // The form as loaded or last saved, with the schedules serialized; a save sends only what differs from it.
  const [loadedData, setLoadedData] = useState({});
  const [currentTheme, setCurrentTheme] = useState('light');
  const [showWifiPassword, setShowWifiPassword] = useState(false);
  const [showApPassword, setShowApPassword] = useState(false);
  const [autowakeupSchedules, setAutoWakeupSchedules] = useState([
    { time: '07:00', days: [true, true, true, true, true, true, true] },
  ]);

  const [importNotice, setImportNotice] = useState(null);
  const [appliedKeys, setAppliedKeys] = useState(() => new Set());
  const appliedKeysRef = useRef(appliedKeys); // For a save, which outlives the render it started in.
  appliedKeysRef.current = appliedKeys;

  const [fetchedSettings, setFetchedSettings] = useState(() => getCachedSettings());
  const [isLoading, setIsLoading] = useState(!fetchedSettings);

  useEffect(() => {
    if (!fetchedSettings) {
      prefetchSettings()
        .then(data => {
          setFetchedSettings(data);
          setIsLoading(false);
        })
        .catch(err => {
          console.error('Failed to prefetch settings:', err);
          setIsLoading(false);
        });
    }
  }, [fetchedSettings]);

  const formRef = useRef();
  const dropdownRef = useRef(null);
  const [dropdownOpen, setDropdownOpen] = useState(false);

  useEffect(() => {
    if (!dropdownOpen) return;

    const handleOutsideClick = event => {
      if (dropdownRef.current && !dropdownRef.current.contains(event.target)) {
        setDropdownOpen(false);
      }
    };

    document.addEventListener('click', handleOutsideClick);
    return () => document.removeEventListener('click', handleOutsideClick);
  }, [dropdownOpen]);

  useEffect(() => {
    if (fetchedSettings) {
      const settingsWithToggle = transformFetchedSettings(fetchedSettings);
      const parsedSchedules = parseAutoWakeupSchedules(fetchedSettings.autowakeupSchedules);
      setAutoWakeupSchedules(parsedSchedules);
      setFormData(settingsWithToggle);
      setLoadedData(withSchedules(settingsWithToggle, parsedSchedules));
    } else {
      const defaultSchedules = parseAutoWakeupSchedules();
      setFormData({});
      setLoadedData(withSchedules({}, defaultSchedules));
      setAutoWakeupSchedules(defaultSchedules);
    }
  }, [fetchedSettings]);

  // The other pages show times in the format the form has, however it got there: loaded, edited, imported or saved.
  // Not in useEffect: Preact drops one that is still waiting when the page is left.
  useLayoutEffect(() => {
    if (formData.clock24hFormat !== undefined) setClock24h(formData.clock24hFormat);
  }, [formData.clock24hFormat]);

  // Listened to here rather than on the Calibration tab, so that the form also takes a result that arrives after a
  // switch to another tab.
  const apiService = useContext(ApiServiceContext);
  const autotunedRef = useRef(0); // Counts results, so a save can tell that one arrived while it was out.
  useEffect(() => {
    const listener = apiService.on('evt:autotune-result', msg => {
      autotunedRef.current += 1;
      setFormData(prev => withAutotunePid(prev, msg.pid));
      setLoadedData(prev => withAutotunePid(prev, msg.pid));
      setAppliedKeys(withoutGainKeys);
    });
    return () => apiService.off('evt:autotune-result', listener);
  }, [apiService]);

  useEffect(() => {
    setCurrentTheme(getStoredTheme());
  }, []);

  const onChange = key => {
    return e => {
      let value = e.currentTarget.value;
      setAppliedKeys(prev => withEditedKey(prev, key));
      if (CHECKBOX_KEYS.includes(key)) {
        value = !formData[key];
      }
      if (key === 'standbyDisplayEnabled') {
        value = !formData.standbyDisplayEnabled;
        const newFormData = {
          ...formData,
          [key]: value,
        };
        if (!value) {
          newFormData.standbyBrightness = 0;
        }
        setFormData(newFormData);
        return;
      }
      if (key === 'dashboardLayout') {
        setDashboardLayout(value);
      }
      setFormData({
        ...formData,
        [key]: value,
      });
    };
  };

  const setField = useCallback((key, value) => {
    setFormData(prev => ({ ...prev, [key]: value }));
  }, []);

  // A machine profile's values are saved even where the form already shows them.
  const applyFields = useCallback(values => {
    setFormData(prev => ({ ...prev, ...values }));
    setAppliedKeys(prev => new Set([...prev, ...Object.keys(values)]));
  }, []);

  const onSmartDoseSaved = useCallback((key, value, settings) => {
    updateSettingsCache(settings);
    setFormData(prev => ({ ...prev, [key]: value }));
    setLoadedData(prev => ({ ...prev, [key]: value }));
    setAppliedKeys(prev => new Set([...prev].filter(applied => applied !== key)));
  }, []);

  const addAutoWakeupSchedule = () => {
    setAutoWakeupSchedules([
      ...autowakeupSchedules,
      {
        time: '07:00',
        days: [true, true, true, true, true, true, true],
      },
    ]);
  };

  const removeAutoWakeupSchedule = index => {
    if (autowakeupSchedules.length > 1) {
      const newSchedules = autowakeupSchedules.filter((_, i) => i !== index);
      setAutoWakeupSchedules(newSchedules);
    }
  };

  const updateAutoWakeupTime = (index, value, field = 'time') => {
    const newSchedules = [...autowakeupSchedules];
    newSchedules[index] = { ...newSchedules[index], [field]: value };
    setAutoWakeupSchedules(newSchedules);
  };

  const updateAutoWakeupDay = (scheduleIndex, dayIndex, enabled) => {
    const newSchedules = [...autowakeupSchedules];
    newSchedules[scheduleIndex].days[dayIndex] = enabled;
    setAutoWakeupSchedules(newSchedules);
  };

  const onSubmit = useCallback(
    async (e, restart = false) => {
      if (e) e.preventDefault();
      // Save & Restart and imports skip native validation, and the tank fields are only mounted on the Machine tab.
      const tankErrors = validateTankCalibration(
        formData.emptyTankDistance,
        formData.fullTankDistance,
      );
      if (
        !isLoading &&
        machine.value.capabilities.ledControl &&
        (tankErrors.empty || tankErrors.full)
      ) {
        if (tab === 'machine') formRef.current.reportValidity();
        else route('/settings/machine');
        return;
      }
      if (smartDoseSaving || submitting) return;
      setSubmitting(true);
      const autotunedBefore = autotunedRef.current;
      const submittedSchedules = autowakeupSchedules;
      const fields = changedFields(
        withSchedules(formData, autowakeupSchedules),
        loadedData,
        appliedKeys,
      );
      // From here on the set collects only keys applied while the save is out.
      setAppliedKeys(new Set());
      let isSaved = false;

      try {
        if (!(await confirmProfileApply(formData, undefined, new Set(Object.keys(fields))))) return;
        // The page handles nothing while the dialog is open. A turn usually lets it take a result that is already
        // waiting; one that arrives later is missed.
        await new Promise(resolve => setTimeout(resolve));
        // An autotune finished before the save went out: its gains are stored already, and older ones must not replace them.
        if (autotunedRef.current !== autotunedBefore) {
          delete fields.pid;
          delete fields.kf;
        }
        let data = await requestSettings({
          method: 'POST',
          body: buildSubmitFormData(fields, restart),
        });
        if (!restart && data.machineHardwareApplyPending) data = await waitForMachineHardware();
        isSaved = true; // Also when the read below fails: the display has the values, so they are not sent again.
        setImportNotice(current => (current === importNotice ? null : current));

        // An autotune finished while the save was out, and the response may be from before it or after it. Only a new read
        // says which gains the display holds now. If it fails, the response is not applied: the page keeps the result.
        for (let seen = autotunedBefore; seen !== autotunedRef.current; ) {
          seen = autotunedRef.current;
          data = await requestSettings();
        }

        const saved = savedFormState(data);
        updateSettingsCache(data);
        // Edits made while the save was out stay; they differ from the saved values, so the next save sends them.
        setFormData(current =>
          withLaterEdits(saved.form, formData, current, appliedKeysRef.current),
        );
        setAutoWakeupSchedules(current =>
          current === submittedSchedules ? saved.schedules : current,
        );
        setLoadedData(saved.loaded);
      } catch (error) {
        console.error('Failed to save settings:', error);
        window.alert(error.message);
      } finally {
        if (!isSaved) {
          const unsavedKeys =
            autotunedRef.current === autotunedBefore ? appliedKeys : withoutGainKeys(appliedKeys);
          setAppliedKeys(later => new Set([...unsavedKeys, ...later]));
        }
        setSubmitting(false);
      }
    },
    [
      formData,
      loadedData,
      autowakeupSchedules,
      appliedKeys,
      importNotice,
      tab,
      route,
      isLoading,
      smartDoseSaving,
      submitting,
    ],
  );

  const onExport = useCallback(() => {
    const autowakeupSchedulesStr = serializeAutoWakeupSchedules(autowakeupSchedules);
    const exported = { ...formData, autowakeupSchedules: autowakeupSchedulesStr };
    READ_ONLY_KEYS.forEach(key => delete exported[key]);
    downloadJson(exported, 'settings.json');
  }, [formData, autowakeupSchedules]);

  const onUpload = async evt => {
    const input = evt.target;
    const file = input.files?.[0];
    if (!file) return;
    try {
      // Merging onto a form that never loaded would save defaults over the real settings.
      if (isLoading || !Object.keys(formData).length) {
        throw new Error(t`Settings have not loaded yet.`);
      }
      const knownKeys = new Set([...Object.keys(formData), ...FORM_ONLY_KEYS]);
      READ_ONLY_KEYS.forEach(key => knownKeys.delete(key));
      const { fields, schedules, ignored, count } = normalizeImportedSettings(
        JSON.parse(await file.text()),
        knownKeys,
      );
      if (!count) throw new Error(t`The file contains no known settings.`);

      setFormData(prev => ({ ...prev, ...fields }));
      setAppliedKeys(prev => new Set([...prev, ...Object.keys(fields)]));
      if (schedules) setAutoWakeupSchedules(schedules);
      if (fields.dashboardLayout !== undefined) setDashboardLayout(fields.dashboardLayout);
      setImportNotice({ error: false, name: file.name, count, ignored });
    } catch (error) {
      setImportNotice({ error: true, name: file.name, message: error.message });
    } finally {
      // Lets the same file be picked again.
      input.value = '';
    }
  };

  const onDiscardImport = useCallback(() => {
    const current = getCachedSettings() ?? fetchedSettings;
    const form = transformFetchedSettings(current);
    const schedules = parseAutoWakeupSchedules(current?.autowakeupSchedules);
    setFormData(form);
    setLoadedData(withSchedules(form, schedules));
    setAutoWakeupSchedules(schedules);
    setImportNotice(null);
    setAppliedKeys(new Set());
  }, [fetchedSettings]);

  const settingsTabs = [
    { id: 'general', label: t`General`, icon: faSliders },
    {
      id: 'machine',
      label: t({ message: 'Machine', context: 'settings tab' }),
      icon: faTemperatureHalf,
      preload: loadMachineTab,
    },
    { id: 'calibration', label: t`Calibration`, icon: faCrosshairs, preload: loadCalibrationTab },
    { id: 'plugins', label: t`Plugins`, icon: faPuzzlePiece, preload: loadPluginsTab },
    { id: 'bluetooth', label: 'Bluetooth', icon: faBluetoothB, preload: loadBluetoothTab },
    { id: 'system', label: t`System & Updates`, icon: faRotate, preload: loadSystemTab },
  ];

  const importName = importNotice?.name;
  const importMessage = importNotice?.message;
  const importCount = importNotice?.count ?? 0;
  const ignoredEntries = importNotice?.ignored?.join(', ');

  return (
    <PageLayout>
      <PageHeader
        title={isApp ? t`Device Settings` : t`Settings`}
        noStack={true}
        tabs={<TabBar tabs={settingsTabs} activeTab={tab} basePath='/settings' />}
        actions={
          <div
            className={`action-dropdown relative ${dropdownOpen ? 'action-dropdown-open' : ''}`}
            ref={dropdownRef}
          >
            <button
              onClick={() => setDropdownOpen(open => !open)}
              className='btn btn-ghost btn-circle text-base-content/85 hover:bg-base-content/10'
              aria-label={t`More options`}
              aria-expanded={dropdownOpen}
            >
              <FontAwesomeIcon icon={faEllipsisVertical} size='lg' />
            </button>
            <ul className='menu action-dropdown-menu bg-base-100 rounded-box border-base-content/10 right-0 z-50 mt-1 w-52 border p-2 shadow-lg'>
              <li>
                <button
                  type='button'
                  onClick={() => {
                    onExport();
                    setDropdownOpen(false);
                  }}
                  className='justify-start gap-2 font-medium'
                  aria-label={t`Export settings`}
                >
                  <FontAwesomeIcon icon={faFileExport} />
                  <span>
                    <Trans>Export Settings</Trans>
                  </span>
                </button>
              </li>
              <li>
                <button
                  type='button'
                  onClick={() => {
                    document.getElementById('settingsImport')?.click();
                    setDropdownOpen(false);
                  }}
                  className='justify-start gap-2 font-medium'
                  aria-label={t`Import settings`}
                >
                  <FontAwesomeIcon icon={faFileImport} />
                  <span>
                    <Trans>Import Settings</Trans>
                  </span>
                </button>
              </li>
            </ul>
            <input
              onChange={onUpload}
              className='hidden'
              id='settingsImport'
              type='file'
              accept='.json,application/json'
            />
          </div>
        }
      />

      {importNotice && (
        <div
          role='alert'
          className={`alert alert-vertical sm:alert-horizontal mb-4 ${importNotice.error ? 'alert-error' : 'alert-info'}`}
        >
          <div className='text-sm'>
            {importNotice.error ? (
              <span>
                <Trans>
                  Could not import {importName}: {importMessage}
                </Trans>
              </span>
            ) : (
              <>
                <span>
                  <Trans>
                    Loaded <Plural value={importCount} one='# setting' other='# settings' /> from{' '}
                    {importName}. All other settings are kept. Save to apply.
                  </Trans>
                </span>
                {importNotice.ignored.length > 0 && (
                  <span className='block text-xs opacity-80'>
                    <Trans>Ignored unknown entries: {ignoredEntries}</Trans>
                  </span>
                )}
              </>
            )}
          </div>
          <div className='flex shrink-0 gap-2'>
            {!importNotice.error && (
              <button
                type='button'
                className='btn btn-sm btn-primary'
                disabled={submitting}
                onClick={() => onSubmit()}
              >
                <Trans>Save Settings</Trans>
              </button>
            )}
            <button
              type='button'
              className='btn btn-sm btn-ghost'
              disabled={submitting && !importNotice.error}
              onClick={importNotice.error ? () => setImportNotice(null) : onDiscardImport}
            >
              {importNotice.error ? t`Dismiss` : t`Discard`}
            </button>
          </div>
        </div>
      )}

      <form
        id='settings-page-form'
        key='settings'
        ref={formRef}
        method='post'
        action='/api/settings'
        onSubmit={onSubmit}
        className={isFormTab ? '' : 'hidden'}
      >
        {tab === 'general' &&
          (isLoading ? (
            <GeneralTabSkeleton />
          ) : (
            <GeneralTab
              formData={formData}
              onChange={onChange}
              profiles={profiles}
              currentTheme={currentTheme}
              setCurrentTheme={setCurrentTheme}
              handleThemeChange={handleThemeChange}
              showWifiPassword={showWifiPassword}
              setShowWifiPassword={setShowWifiPassword}
              showApPassword={showApPassword}
              setShowApPassword={setShowApPassword}
            />
          ))}
        {tab === 'machine' &&
          (isLoading ? (
            <MachineTabSkeleton />
          ) : (
            <LazyMachineTab
              formData={formData}
              onChange={onChange}
              setField={setField}
              applyFields={applyFields}
              profiles={profiles}
            />
          ))}
        {tab === 'plugins' &&
          (isLoading ? (
            <PluginsTabSkeleton />
          ) : (
            <LazyPluginsTab
              onSmartDoseSaved={onSmartDoseSaved}
              onSmartDoseSaving={setSmartDoseSaving}
              settingsDisabled={submitting}
              formData={formData}
              onChange={onChange}
              autowakeupSchedules={autowakeupSchedules}
              addAutoWakeupSchedule={addAutoWakeupSchedule}
              removeAutoWakeupSchedule={removeAutoWakeupSchedule}
              updateAutoWakeupTime={updateAutoWakeupTime}
              updateAutoWakeupDay={updateAutoWakeupDay}
            />
          ))}

        {isFormTab && (
          <StickyFormFooter
            submitting={submitting || smartDoseSaving}
            onRestart={e => onSubmit(e, true)}
          />
        )}
      </form>

      {tab === 'calibration' && (
        <LazyCalibrationTab formData={formData} onChange={onChange} setField={setField} />
      )}
      {tab === 'bluetooth' && (isLoading ? <BluetoothTabSkeleton /> : <LazyBluetoothTab />)}
      {tab === 'system' && (isLoading ? <SystemTabSkeleton /> : <LazySystemTab />)}
    </PageLayout>
  );
}
