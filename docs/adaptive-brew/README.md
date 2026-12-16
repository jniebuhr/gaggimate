# Adaptive brew profiles

These examples require firmware that supports adaptive profiles, a pressure-limited variable-speed pump and a physical scale. Older firmware may ignore the new fields. The examples have been replayed with synthetic inputs, not calibrated on a machine.

- [Timed espresso](adaptive-timed-yield.json) aims for 36 g in 30 s, including 4 s of preinfusion. The separate hard stop is 45 s.
- [Low-temperature rapid shot](adaptive-bloom-flow.json): 16 g suggested dose, 85 → 84 → 82 °C, measured handoffs at 6 and 62 g, final target 80 g.
- [Gravity drawdown](adaptive-bloom-gravity.json): prewet, bloom, seed, slow main and up to 45 s of drawdown. Pump off, valve open in drawdown. The phase can finish early on sustained low flow and low pressure. There is no automatic vent command.

## Choose the control strategy

Open a Pro profile and turn on **Adaptive brew control** in **Profile Information**. Choose a strategy, then open **Limits and tuning** to adjust the defaults. Turning the switch off keeps the stored settings and phase programs inactive.

Use **+** beside **Adaptive phase settings** to add individual fields. Use the trash button to remove one. The adaptive exit conditions must all hold together. Each ordinary **Stop when** condition can still end the phase independently. Expand **Phase program (JSON)** only if you need an expression.

Set `adaptive.enabled` to true. Each phase needs an explicit flow-mode pump object, with a positive pressure limit when pumping. Select the strategy in the extended profile editor or set `adaptive.mode`:

- **track** (default) supports either timed yield (below) or a fixed outflow per phase. For fixed outflow, after the first 0.4 g, the firmware corrects the profile flow towards the phase's `adaptive.targetOutflow` (g/s). The correction is 0.2 times the flow error, bounded by `maxFlowCorrection` (ml/s) and `correctionSlewPerSecond` (ml/s²). Both must be positive to track. A slow shot can request more pump flow. This is not the gravity strategy.
- **drain**: the profile flow is a ceiling. Before first drops there is bounded prewetting. After first drops, estimated drainage plus the remaining soft retention budget divided by 5 s limits injection. At or above `resumeRetentionMl`, injection cannot exceed smoothed outflow. With no gain for 1.5 s after first drops, the request goes to zero. Flow reductions take effect immediately; increases use the configured slew (0.2 ml/s² if unset). Do not set a positive `targetOutflow` in this mode.

Estimated retention is cumulative modeled pump water minus relative cup-weight gain, floored at zero and using 1 g ≈ 1 ml. It includes absorbed water and model error. **It does not measure basket level or guarantee against overflow.** The gravity example uses a 9 ml soft budget and pauses at 16 ml even if no drops have appeared. Thresholds depend on the dose, basket and machine. In drain mode, `pauseRetentionMl` must exceed `resumeRetentionMl`; in track mode set both to zero to disable this guard.

Missing or stale physical samples inhibit pumping. The pump model never substitutes for a disconnected scale. Tare and reconnect rebaseline the rate without treating a weight jump as drainage. A retention pause survives phase changes and reconnection until retention falls to the resume threshold. Timeouts keep running while paused. A lost or decreasing pump counter ends the adaptive shot. `pausePumpedMl` and `maxShotSeconds` are shot-wide hard stops, not phase targets (defaults: 120 ml and 45 s).

## Aim for a weight in a given time

In **Track**, set **Target shot time** (`adaptive.targetShotSeconds`) and use the existing final **Weight reached** or **Ratio reached** target. For example, 18 g at 1:2 gives 36 g. Adjusting the dose to 19 g changes the goal to 38 g. Zero or an omitted time disables pacing. When switching to Drain, remove any existing time with the trash button. Switching back before removal preserves the value.

The shot clock includes preinfusion and pauses. Pacing starts in brew phases once the scale has gained 0.4 g. For example, with 12 g in the cup at 15 s, a 36 g / 30 s shot needs another 24 g in 15 s. The controller caps the pump request at about 1.6 ml/s, using 1 ml ≈ 1 g. Each fresh sample updates the ceiling from the remaining weight divided by the remaining time (at least 0.1 s). Only the final stop applies any tail prediction.

The lower of the phase flow, any JSON flow limit and the pacing ceiling wins. Reductions apply immediately. Increases follow `correctionSlewPerSecond` (default 0.2 ml/s² when unset or zero). The pump controller still enforces the pressure ceiling. Actual pressure can fall with reduced flow. Pacing never raises the pressure limit. After the goal time the pacing ceiling drops out with the same upward slew. A slow shot can finish late or time out below target.

- Use a final brew phase with the valve open, positive flow and exactly one positive weight or ratio target (≥). A ratio needs a positive dose.
- Keep the time below `maxShotSeconds`. Allow enough total phase duration, including any shorter `fallbackDuration`. Early exits and hard stops still take precedence.
- Leave `targetOutflow` off in brew phases. `maxFlowCorrection` applies only to fixed outflow tracking. Preinfusion retains its own settings.

## Program a phase in JSON

Add a `program` object alongside a phase's `pump` and `adaptive` fields, or paste the object into **Phase program** in the editor. For example, the slow main phase can allow up to 0.25 ml/s more than measured drainage, but never exceed the ramp or the drain controller's tighter limit:

```json
{
  "flow": [
    "if",
    "firstDrop",
    ["min", "baseFlow", ["+", "outflow", 0.25]],
    "baseFlow"
  ]
}
```

Another example lowers the pressure ceiling after 30 g, reduces temperature by 2 °C and asks to end the phase after 10 seconds if retention exceeds 12 ml:

```json
{
  "pressureLimit": ["if", [">", "weight", 30], 3, "pressureLimit"],
  "temperature": ["-", "temperature", 2],
  "exitWhen": ["if", [">", "phaseSeconds", 10], [">", "retention", 12], 0]
}
```

Each output is optional. The inputs are read-only, before applying this phase's expressions:

| Inputs                                     | Meaning                                                                                                       |
| ------------------------------------------ | ------------------------------------------------------------------------------------------------------------- |
| `baseFlow`, `pressureLimit`, `temperature` | Profile ramp flow (ml/s), pressure ceiling (bar), temperature target (°C)                                     |
| `outflow`, `pumpFlow`, `pressure`          | Smoothed scale rate (g/s), estimated pump flow (ml/s), measured pressure (bar)                                |
| `weight`, `pumped`, `retention`            | Relative shot weight gain (g), pumped water and estimated retention (ml)                                      |
| `phaseWeight`, `phasePumped`               | Weight gain (g) and pumped water (ml) since phase entry                                                       |
| `phaseSeconds`, `shotSeconds`, `firstDrop` | Elapsed times and first-drop flag (0 or 1)                                                                    |
| `targetWeight`, `targetShotSeconds`        | Recipe yield in grams (including ratio adjustment) and target time in seconds. Each is zero when unavailable. |

Use `[operator, left, right]` for `+`, `-`, `*`, `min`, `max`, `<`, `>`, or `["if", condition, yes, no]`. Comparisons return 0 or 1; nonzero is true. Both branches must evaluate to finite numbers. Each expression allows 31 nodes, four nested operators and finite constants from −10000 to 10000. Unknown names, invalid arity and excessive complexity are rejected at load. The evaluator runs bounded instructions, not scripts.

A flow expression can further limit timed yield. It replaces fixed outflow tracking: set `targetOutflow` to 0 or omit it. Flow, pressure and temperature expressions can only lower their respective profile targets. A zero pressure result inhibits pumping rather than removing the limit. Programs cannot operate the valve, override pump-off phases, change the shot caps or bypass the drain guard. Leave the editor blank to remove a program. Disabling adaptive mode keeps the program stored but inactive.

`exitWhen` joins the phase's adaptive conditions with AND. After `minimumDuration`, conditions must stay true for the larger of `holdDuration` and `debounceMs`. An outflow-below test requires first drops. Existing phase targets, duration and `fallbackDuration` remain independent ways to end a phase.

## Final weight and charts

In the single-shot chart, use the legend (**Show legend** on mobile) to turn on **Scale outflow**, **Retained water**, **Estimated pause** or **Predicted yield**. These overlays start hidden. The available choices depend on the recorded data and the profile. For example, an estimated pause only appears when the reconstructed retention reaches its threshold. The original **Weight Flow** line has its own switch.

`tailSeconds` applies only to the final adaptive weight stop. It replaces the legacy delay term with smoothed scale outflow times tail seconds, capped at 8 g. Intermediate weight handoffs use measured weight. `interpolateTemperature` follows the phase transition. Chart estimates are reconstructed from recorded samples and available profile settings, not a log of controller decisions. Shot notes do not infer actual dose from a recipe name.
