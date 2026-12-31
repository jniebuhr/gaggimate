// Matches the system profile IDs in ProfileManager.h; these are seeded by the firmware and cannot be deleted.
export const SYSTEM_PROFILE_IDS = ['flush', 'descale'];

// Matches MANUAL_PROFILE_ID in ProfileManager.h: a shot run by hand on the display
export const MANUAL_PROFILE_ID = 'manual';

export const isSystemProfile = id => SYSTEM_PROFILE_IDS.includes(id);
