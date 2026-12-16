#pragma once
#include "GrinderSettings.h"

// Whether the selected profile's grinder settings are handed to the connected grinder. Pure, so it can be tested on the host.
//  - Settings with a grind size, rpm or feed rpm always count (what drivers got before the dose was a value of its own).
//  - A dose alone counts only for a grinder that takes it (BluetoothGrinder::supportsDose()), so e.g. the Motto 80 still
//    skips a dose-only profile.
//  - Unchanged settings are only resent when forced (connect), not on every profile select.
inline bool shouldSyncGrinderSettings(const GrinderSettings &settings, const GrinderSettings &lastSent, bool force,
                                      bool grinderSupportsDose) {
    const bool hasContent = !settings.isEmpty() || (grinderSupportsDose && settings.hasDose());
    return hasContent && (force || settings != lastSent);
}
