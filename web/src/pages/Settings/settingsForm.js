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
  'homeAssistant',
  'momentaryButtons',
  'heaterCoordinationEnabled',
  'delayAdjust',
  'clock24hFormat',
  'autowakeupEnabled',
  'smartGrindToggle',
];

export function splitPidString(pidString) {
  if (!pidString) return { pid: pidString, kf: '0.000' };
  const parts = pidString.split(',');
  if (parts.length >= 4) {
    return { pid: parts.slice(0, 3).join(','), kf: parts[3] };
  }
  return { pid: pidString, kf: '0.000' };
}

// Marks the PID gains as set by the user (typed, taken from a machine profile or imported) when the change includes
// them, even if they equal the ones shown: the form may hold gains that are older than the display's.
export function withEdit(formData, fields) {
  const gains = 'pid' in fields || 'kf' in fields;
  return { ...formData, ...fields, ...(gains ? { pidEdited: true } : {}) };
}

// Autotune stores its gains on the display directly, so a save sends the gains only when the user set them. Otherwise a
// form loaded before an autotune would write the old gains back.
export function withoutUneditedPid(formData) {
  const { pidEdited, ...fields } = formData;
  if (!pidEdited) {
    delete fields.pid;
    delete fields.kf;
  }
  return fields;
}

// Shows autotuned gains in a loaded form without touching its other, possibly unsaved, fields. A form that has not
// loaded yet stays empty so that it is not mistaken for a loaded one.
export function withAutotunePid(formData, pidString) {
  if (!pidString || !Object.keys(formData).length) return formData;
  return { ...formData, ...splitPidString(pidString), pidEdited: false };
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
