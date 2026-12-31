import { getDashboardLayout } from '../../utils/dashboardManager.js';

// Shared between the settings page and the setup wizard.
export const CHECKBOX_KEYS = [
  'tankLevelEnabled',
  'steamLevelEnabled',
  'albaRefillInterlock',
  'homekit',
  'boilerFillActive',
  'smartGrindActive',
  'smartDoseActive',
  'smartDoseAutomagic',
  'dosingCupEnabled',
  'portafilterEnabled',
  'mahlkonigActive',
  'mahlkonigRealStatus',
  'homeAssistant',
  'momentaryButtons',
  'heaterCoordinationEnabled',
  'delayAdjust',
  'clock24hFormat',
  'autowakeupEnabled',
  'smartGrindToggle',
  'pressureOffsetFlowDerived',
];

export function splitPidString(pidString) {
  if (!pidString) return { pid: pidString, kf: '0.000' };
  const parts = pidString.split(',');
  if (parts.length >= 4) {
    return { pid: parts.slice(0, 3).join(','), kf: parts[3] };
  }
  return { pid: pidString, kf: '0.000' };
}

// Never saved, exported or imported: device facts GET /api/settings reports for display only.
export const READ_ONLY_KEYS = [
  'deviceIp',
  'setupDone',
  'apMode',
  'setupStep',
  'machineHardwareApplyPending',
  'machineHardwareReady',
  'machineHardwareError',
  'steamControlsAvailable',
  'machineProfileBoard',
  'machineProfileCapabilities',
  'machineHardwareConfiguration',
  'machineProfileSupportedFields',
];

// The display changes the gains by itself after an autotune, and a page that missed the result shows the older ones.
// Gains the user types are therefore sent even when they equal the shown ones.
export function withEditedKey(appliedKeys, key) {
  return key === 'pid' || key === 'kf' ? new Set([...appliedKeys, key]) : appliedKeys;
}

// An autotune result replaces the gains on the module and in the form, so earlier gains must not be sent on top of it.
export function withoutGainKeys(appliedKeys) {
  if (!appliedKeys.has('pid') && !appliedKeys.has('kf')) return appliedKeys;
  return new Set([...appliedKeys].filter(key => key !== 'pid' && key !== 'kf'));
}

// Form fields that are parts of one stored setting, or that limit each other. A change to one saves them all: the page
// checked the limits against its own values, and another client may have stored different ones since.
const FIELD_GROUPS = [
  ['pid', 'kf'],
  ['button0', 'button1', 'button2'],
  ['emptyTankDistance', 'fullTankDistance'],
  ['systemLedBrightness', 'systemLedMinBrightness'],
  ['baristaLedBrightness', 'baristaLedMinBrightness'],
];

// The display changes some settings by itself (PID gains after an autotune, learned brew and grind delays, the steam
// and water temperatures set on its screen), and other clients can change any of them. Saving only what differs from
// the loaded values keeps an older form from writing those back. Fields set by an import or a machine profile are
// saved even when they look unchanged, since the loaded values may be older than the display's.
export function changedFields(formData, loaded, appliedKeys) {
  const changed = new Set(
    Object.keys(formData).filter(
      key => appliedKeys.has(key) || String(formData[key]) !== String(loaded[key]),
    ),
  );
  for (const group of FIELD_GROUPS) {
    if (group.some(key => changed.has(key))) group.forEach(key => changed.add(key));
  }
  return Object.fromEntries([...changed].map(key => [key, formData[key]]));
}

export function buildSubmitFormData(fields, restart) {
  const formDataToSubmit = new FormData();

  for (const [key, value] of Object.entries(fields)) {
    if (value === undefined || value === null || READ_ONLY_KEYS.includes(key)) continue;

    if (CHECKBOX_KEYS.includes(key)) {
      // Explicit, also when off: the firmware leaves absent booleans untouched (GM-214).
      formDataToSubmit.set(key, value ? '1' : '0');
    } else {
      formDataToSubmit.set(key, String(value));
    }
  }

  if ('button0' in fields) {
    formDataToSubmit.set('buttonBehavior', `${fields.button0},${fields.button1},${fields.button2}`);
  }

  if (fields.pid && fields.kf !== undefined) {
    formDataToSubmit.set('pid', `${fields.pid},${fields.kf}`);
  }

  if ('standbyDisplayEnabled' in fields && !fields.standbyDisplayEnabled) {
    formDataToSubmit.set('standbyBrightness', '0');
  }

  if (restart) {
    formDataToSubmit.append('restart', '1');
  }

  return formDataToSubmit;
}

// Shows autotuned gains in a loaded form without touching its other, possibly unsaved, fields. A form that has not
// loaded yet stays empty so that it is not mistaken for a loaded one.
export function withAutotunePid(formData, pidString) {
  if (!pidString || !Object.keys(formData).length) return formData;
  return { ...formData, ...splitPidString(pidString) };
}

export function splitButtons(buttonBehavior) {
  if (!buttonBehavior) return {};
  const [button0, button1, button2] = buttonBehavior.split(',');
  return { button0, button1, button2 };
}

export function withSchedules(form, schedules) {
  return { ...form, autowakeupSchedules: serializeAutoWakeupSchedules(schedules) };
}

// The page after a save shows what the display stored, and compares the next save against it. The schedules are
// replaced too: rows kept from before would differ from the stored ones and be sent again by the next save.
export function savedFormState(data) {
  const form = {
    ...data,
    ...(data.pid ? splitPidString(data.pid) : {}),
    ...splitButtons(data.buttonBehavior),
    standbyDisplayEnabled: data.standbyBrightness > 0,
    // Stored in the browser, so the display's answer does not have it.
    dashboardLayout: getDashboardLayout(),
  };
  const schedules = parseAutoWakeupSchedules(data.autowakeupSchedules);
  return { form, schedules, loaded: withSchedules(form, schedules) };
}

// Fields edited while a save was out keep their value instead of the saved one, so the next save sends them. A gain counts
// as edited only when it is in `appliedKeys`: an autotune result changes the form's gains too.
export function withLaterEdits(savedForm, submittedForm, currentForm, appliedKeys) {
  const edited = Object.keys(currentForm).filter(
    key =>
      appliedKeys.has(key) ||
      (key !== 'pid' && key !== 'kf' && currentForm[key] !== submittedForm[key]),
  );
  // The toggle decides whether the brightness is sent, so an edit of either keeps both.
  const standby = ['standbyDisplayEnabled', 'standbyBrightness'];
  if (standby.some(key => edited.includes(key))) edited.push(...standby);
  return { ...savedForm, ...Object.fromEntries(edited.map(key => [key, currentForm[key]])) };
}

export function parseAutoWakeupSchedules(autowakeupSchedules) {
  const defaultSchedule = [{ time: '07:00', days: [true, true, true, true, true, true, true] }];
  if (!autowakeupSchedules) {
    return defaultSchedule;
  }
  const schedules = [];
  if (typeof autowakeupSchedules === 'string' && autowakeupSchedules.trim()) {
    const scheduleStrings = autowakeupSchedules.split(';');
    for (const scheduleStr of scheduleStrings) {
      const [time, daysStr, offTime] = scheduleStr.split('|');
      if (time && daysStr && daysStr.length === 7) {
        const days = daysStr.split('').map(d => d === '1');
        schedules.push({ time, days, offTime: offTime || '' });
      }
    }
  }
  return schedules.length > 0 ? schedules : defaultSchedule;
}

export function serializeAutoWakeupSchedules(autowakeupSchedules) {
  return autowakeupSchedules
    .map(schedule => {
      const entry = `${schedule.time}|${schedule.days.map(d => (d ? '1' : '0')).join('')}`;
      return schedule.offTime ? `${entry}|${schedule.offTime}` : entry;
    })
    .join(';');
}
