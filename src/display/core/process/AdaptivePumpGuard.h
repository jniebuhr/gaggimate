#ifndef ADAPTIVE_PUMP_GUARD_H
#define ADAPTIVE_PUMP_GUARD_H

#include <cmath>

inline bool shouldInhibitAdaptivePump(bool adaptiveEnabled, bool pressureCapability, bool advancedFlowPhase, bool paused,
                                      float requestedFlow) {
    return adaptiveEnabled &&
           (!pressureCapability || !advancedFlowPhase || paused || !std::isfinite(requestedFlow) || requestedFlow <= 0.0f);
}

#endif
