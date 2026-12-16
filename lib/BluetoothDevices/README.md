# BluetoothDevices

Drivers for Bluetooth LE coffee devices behind one interface. It started as the
[esp-arduino-ble-scales](https://github.com/gaggimate/esp-arduino-ble-scales) library (MIT, see `LICENSE`) and now
lives in the GaggiMate repository, generalised from scales to typed devices.

## Concepts

| Type | Role |
|---|---|
| `BluetoothDevice` | What every device has: name, address, RSSI, connect/disconnect/update, optional battery level and power-off. |
| `BluetoothScale` | Sub-interface for scales: weight callback, tare, optional flow rate, stopwatch and weight unit. |
| `BluetoothGrinder` | Sub-interface for grinders: `applySettings()` (dose, grind size, rpm, feed rpm), reported settings and state, and for grinders with a scale of their own grind by weight (`startGrindByWeight()`, `stopGrind()`, `getGrindProgress()`). Every capability has a `supports...()` query that defaults to false. |
| `BluetoothDeviceRegistry` | Maps an advertised device to the driver that implements its protocol. |
| `BluetoothDeviceScanner` | Continuous scan that collects every device a registered driver claims, tagged with its type. |

`device->getType()` tells the kinds apart; `asScale()` / `asGrinder()` return the typed view (or `nullptr`) without
RTTI. `BluetoothDevices::registerBuiltinDrivers()` registers everything listed below.

The firmware side is `src/display/plugins/BluetoothDevicesPlugin`: it keeps at most one connected device per type,
remembers the paired device of each type and reconnects it when it shows up in the scan.

## Supported devices

Scales: Acaia (Lunar, Pearl, Pearl S, Pyxis, Umbra), Bookoo Themis (Mini, Ultra), Decent Scale, EspressiScale,
DiFluid Microbalance, Eclair, Eureka Precisa, Felicita, Timemore Black Mirror, Timemore Dot / Basic 3.0 Link,
Varia AKU, WeighMyBru, MyScale.

Grinders: Bookoo Motto 80 (`grinders/bookoo_motto.*`, grinder firmware v1.2.19.0820 or newer). Protocol reference:
<https://github.com/BooKooCode/OpenSource/tree/main/bookoo_motto80>. Settings go into a preset that GaggiMate owns (fixed
uid, added behind the user's presets) and then selects; its name is the recipe label plus the dose, as the protocol has
no dose field. Values the recipe leaves unset come from the grinder's general settings. With all 10 presets in use the
driver writes the general settings instead. The grinder exposes no start/stop command, and its burr gap is manual: the
grind size only sets the displayed value.

Smart Grind By Weight (`grinders/jaapp_gbw_grinder.*`, protocol `jaapp-gbw`, advertised as `jaapp-gbw`). A grinder with
its own load cell, built on the Bookoo Motto 80 transport (fragment frame v1, JSON request/response/broadcast,
`appHello` handshake), so framing comes from `bookoo_motto_protocol.*`. The contract is `docs/JAAPP-GBW-PROTOCOL.md` in the
Smart Grind By Weight repository, with the conformance vectors `tools/tests/jgbw_vectors.json`; `test/test_jaapp_gbw` runs a
copy of them. It differs from the Motto in these ways:

- The grinder announces what it accepts in `baseInfo.caps`: `grindByWeight`, `profile`, and `grindSize` and `rpm` with
  limits. `supportsGrindByWeight()`, `supportsDose()`, `supportsGrindSize()` and `supportsRpm()` follow those flags, and
  are false before the handshake, for any other `device` value and after the link is lost. The grinder has no feed rpm.
- Start and stop: `startGrindByWeight(grams)` (5.0 to 60.0 g, the grinder waits 3 s in a lead-in that a person at the
  grinder can cancel) and `stopGrind()`, which goes out at once even while another request waits. Weight, phase, target and
  the result of the last grind are in `getGrindProgress()`; its `devState` names the grinder's own state (`IDLE`, `DONE`,
  `SETTING`, `WARNING`, ...), which tells a `NOT_READY` on the result screen from one in a menu. Both calls may come from any task; `update()` sends them, as no
  NimBLE call may be made elsewhere.
- Profile transfer: `applySettings()` hands over the recipe's dose (required), grind size and rpm, which become the
  grinder's Profile Dose and appear on its PROFILE page (`select`). The grinder replaces the whole profile, so a size or rpm
  the recipe lacks is cleared there. The driver reads the grinder's profile first and sends nothing when it already
  matches, sends only while the grinder is on its READY screen or in a menu, never from a start until its end, and keeps
  only the latest recipe. `RATE_LIMITED` is retried after 1.1 s, `BUSY` and `UI_BUSY` shortly, each at most 3 times; a
  refusal because of the grinder's state (`NOT_READY`, `EDIT_IN_PROGRESS`, `COMMAND_IN_FLIGHT`, `UPDATING`) waits for the
  next state change. A change made on the grinder itself (`profileRev`) is only read back, never overwritten.
- A dose outside the grinder's range is not sent (a log line says so); a size or rpm it does not take, or that is
  outside its limits, is left out and the rest still goes.
- The protocol has no authentication; anyone in Bluetooth range can start the grinder while its link is on.

How GaggiMate uses it (`Controller::isGrindByWeightAvailable()`, `display/core/GrindRouting.h`): only the grind paths
see the capability, never brew-by-weight or `isVolumetricAvailable()`. The grind screen and the web grind card offer the
weight mode while the grinder is capable (it wins over a Bluetooth scale). On each connect of a grinder with grind by weight the weight mode is selected; the user can switch to time afterwards and that choice holds until the next connect (which includes a wake from standby or a Bluetooth reconnect). START in weight mode sends
`startGrindByWeight(grams)` with the grind target as its transient grams: the Profile Dose is never written from there and
GaggiMate's grind relay does not run. A relay-less grind process (`GrindByWeightProcess`) follows `getGrindProgress()`
(lead-in, grinding, weight, result); STOP sends `stopGrind()` at once, and a refused or lost start, a lost link or a grinder
that leaves the grind end it. Standby and errors end the process first, and the plugin flushes the pending stop before it disconnects. A lost controller link only switches to standby: the Bluetooth link drops, the process ends as lost and the grinder finishes by itself. It never feeds the predictive grind delay and fires no `controller:grind:*` events. A refused start or a grinder fault shows one short notice for 3 s, as a pastel-red pop-up in the middle of the grind screen, and as a warning note on the web grind card (web telemetry key `gn`). The texts come from a fixed table in `display/core/GrindNotice.h`, never from anything the grinder sends; codes it does not know map to "GBW fault, unknown reason". A normal result or a stop from GaggiMate shows none. With no GBW connected, a grind starts as the usual relay grind with no notice. The grind target accepts the range the grinder advertises (5 to 60 g for the GBW); a target outside it is refused with "Target outside GBW range".

The ground weight is also kept for the next shot (`display/core/GrindDose.h`, `Controller::peekPendingGrindDose()`): a GBW grind that ends `DONE` with result `OK`, `OVERSHOOT` or `MAX_PULSES` and a settled weight, or a scale grind that ends within 1.0 g below its target or above it, leaves its final weight (0.1 g, 1 to 100 g). The shot history writes it as `doseIn` in the note of the next saved shot, once; a discarded short shot does not use it, a new grind replaces it and standby clears it. It is never written to the profile dose or the brew target.

The scanner lists a grinder only if its name starts with `jaapp-gbw`; a board still on firmware with the older name
`GrindByWeight` speaks another protocol and is not claimed.

## Adding a device

1. Derive from `BluetoothScale` or `BluetoothGrinder` and implement the protocol. For a new *kind* of device add a
   `BluetoothDeviceType`, a sub-interface next to the existing two and an `asX()` view.
2. Add a registration helper with a `handles()` matcher (usually on the advertised name) that calls
   `BluetoothDeviceRegistry::getInstance()->registerDriver<YourDevice>("plugin-id", &handles)`; the device type comes
   from `YourDevice::TYPE`.
3. Call it from `BluetoothDevices::registerBuiltinDrivers()` and add the model name to the web UI
   (`web/src/utils/scaleModels.js` or `bluetoothDevices.js`).

Notifications arrive on the NimBLE host task. Keep protocol logic that needs no radio in its own file, like
`grinders/bookoo_motto_protocol.*`, so it can be unit-tested on the host (`pio test -e native -f test_bookoo_motto`).
