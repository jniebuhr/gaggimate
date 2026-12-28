// Compiles the production Controller and its host-side dependencies into this
// native test suite. The sim platform shims and mock comms let Controller.cpp
// run without ESP32/Arduino hardware.
#include "display/core/Controller.cpp"
#include "display/core/Settings.cpp"
#include "display/core/PluginManager.cpp"
#include "display/core/utils.cpp"
#include "display/core/ProfileManager.cpp"
#include "display/core/MachineProfiles.cpp"
#include "display/util/ColorConversion.cpp"
#include "sim/comms/GaggiMateClient.cpp"
#include "sim/comms/MockController.cpp"
#include "sim/platform/arduino_shim.cpp"
#include "sim/platform/fs_shim.cpp"
#include "sim/platform/preferences_shim.cpp"
#include "sim/platform/arduino/Print.cpp"
#include "sim/platform/arduino/Stream.cpp"
#include "sim/platform/arduino/WString.cpp"
