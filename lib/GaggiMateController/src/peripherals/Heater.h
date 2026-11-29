#ifndef HEATER_H
#define HEATER_H
#include "Autotune/Autotune.h"
#include "HeatBalancePredictor.h"
#include "Max31855Thermocouple.h"
#include "TemperatureSensor.h"
#include <SimplePID/SimplePID.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <memory>
#include <mutex>

constexpr float MAX_AUTOTUNE_TEMP = 125.0f;
constexpr float TUNER_OUTPUT_SPAN = 1000.0f;

using heater_error_callback_t = std::function<void()>;
using heater_autotune_fail_callback_t = std::function<void()>;
// Kff = combinedKff = output units per watt (disturbance feedforward), derived
// in Heater::loopAutotune as 1000 / heaterWattage when wattage > 0; 0 when the
// caller didn't supply a wattage.
using pid_result_callback_t = std::function<void(float Kp, float Ki, float Kd, float Kff)>;

// Lag compensation for boilers whose sensor reacts long after the heater; every value <= 0 keeps the legacy behaviour
// for that part.
struct HeaterLagSettings {
    float derivativeFilterS = 0.0f; // low-pass time constant on the D term
    float integralZoneC = 0.0f;     // integrate only within this |error| band, and pause the integral while water flows
                                    // and for sensorDeadTimeS afterwards
    float sensorDeadTimeS = 0.0f;   // delay from heater power to the sensor reacting
    // Heat-balance predictor, with sensorDeadTimeS: the PID then runs on measured + not-yet-seen temperature change.
    float modelHeaterW = 0.0f;
    float modelHeatRate = 0.0f;  // degC/s at full power
    float modelLossW = 0.0f;     // standing loss saved from an earlier run to start from (<= 0: default guess)
    float waterDeadTimeS = 0.0f; // delay from water flowing to the sensor reacting (<= 0: same as sensorDeadTimeS)
    float valveDumpMl = 0.0f;    // water a 3-way valve dumps when a flush or shot ends (<= 0: none)
};

class HeaterCoordinator;

class Heater {
  public:
    Heater(TemperatureSensor *sensor, uint8_t heaterPin, const heater_error_callback_t &error_callback,
           const pid_result_callback_t &pid_callback, const heater_autotune_fail_callback_t &autotune_fail_callback = nullptr);
    void setup();
    void loop();

    void setSetpoint(float setpoint);
    float getSetpoint() { return setpoint; };
    float getDutyCycle() const { return output / TUNER_OUTPUT_SPAN * 100.0f; }
    void setTunings(float Kp, float Ki, float Kd);
    void autotune(int testTimeSec, int windowSize, int heaterWattage);
    bool isAutotuning() const { return autotuning; }
    // Safety off: clears the setpoint and aborts a running autotune.
    void stop();
    // Must be attached before setup() starts the heater task.
    void setCoordinator(HeaterCoordinator *coordinator) { this->coordinator = coordinator; }

    // Thermal feedforward control
    void setThermalFeedforward(float *pumpFlowPtr = nullptr, float incomingWaterTemp = 23.0f, int *valveStatusPtr = nullptr);
    void setFeedforwardScale(float combinedKff); // Set combined Kff value (output units per watt)

    void setLagCompensation(const HeaterLagSettings &lag);
    // Pump power (0 = off): the flush signal for the integral pause on boards without measured flow (Standard).
    void setPumpPowerSource(const float *pumpPowerPtr) { pumpPower = pumpPowerPtr; }
    float getControlTemperature() const { return controlTemperature; }
    // Predictor's learned standing loss (W), 0 while the predictor is off.
    float getLearnedLossWatts();

  private:
    void setupPid();
    void setupAutotune(int testTimeSec, int windowSize, int heaterWattage);
    void loopPid();
    void loopAutotune();
    float softPwm(uint32_t windowSize);
    void requestOutput(bool on);
    void writeOutput(bool on);
    void plot(float optimumOutput, float outputScale, uint8_t everyNth);
    float calculateDisturbanceFeedforwardGain();
    float calculateSafetyScaling(float tempError);
    void recordFlow();
    void updateLagCompensation();
    void resetPredictorInputs(); // caller holds lagMutex
    TemperatureSensor *sensor;
    uint8_t heaterPin;
    xTaskHandle taskHandle;
    std::unique_ptr<SimplePID> simplePid;
    std::unique_ptr<Autotune> autotuner;

    heater_error_callback_t error_callback;
    pid_result_callback_t pid_callback;
    heater_autotune_fail_callback_t autotune_fail_callback;
    HeaterCoordinator *coordinator = nullptr;

    float temperature = 0.0f;        // measured (what safety checks and telemetry use)
    float controlTemperature = 0.0f; // PID input: measured + predictor correction
    float output = 0.0f;
    float setpoint = 0.0f;
    int plotCount = 0;

    unsigned long windowStartTime = 0;

    // Autotune variables
    std::atomic<bool> autotuning{false};
    // Stashed at autotune-start (BLE field 3) so loopAutotune can derive
    // combinedKff = 1000 / wattage on completion. 0 ⇒ caller didn't supply
    // wattage (older display firmware) ⇒ skip combinedKff derivation.
    int autotuneHeaterWattage = 0;

    // Thermal feedforward variables
    float *pumpFlowRate = nullptr;
    int *valveStatus = nullptr;
    const float *pumpPower = nullptr; // fallback flow signal when pumpFlowRate is null
    float lastSafetyFactor = 1.0f;    // For smooth safety scaling transitions
    float incomingWaterTemp = 23.0f;
    float heaterEfficiency = 0.95f; // 95% efficiency (immersion heater)
    float heatLossWatts = 5.0f;     // 5W heat loss (well-insulated boiler)
    float combinedKff = 0.0f;       // Combined feedforward gain (output units per watt) - disabled by default

    // Lag compensation state (written from the comms task, read on the heater task)
    std::mutex lagMutex;
    HeatBalancePredictor predictor;
    bool integralZoneActive = false;
    uint32_t integralHoldTailMs = 0;
    uint32_t lastFlowMs = 0;
    bool flowSeen = false;
    bool waterFlowing = false;
    uint32_t lastFlushMs = 0; // flow above HeatUpBoost::FLUSH_FLOW (a flush or shot, not steam pump assist)
    bool flushSeen = false;
    uint32_t lastPredictorMs = 0;
    bool predictorPrimed = false;
    // Predictor inputs added up every heater tick between predictor steps: the element's real on-time (after any
    // dual-boiler coordination) and measured water volume, so short pulses between steps still count.
    std::atomic<bool> elementOn{false};
    uint32_t lastInputMs = 0;
    float inputIntervalMs = 0.0f;
    float elementOnMs = 0.0f;
    float waterMl = 0.0f;
    bool valveFlowSeen = false; // some of this step's water went through the open brew valve (see recordFlow())

    // Thermal model constants
    static constexpr float WATER_DENSITY = 1.0f;        // g/ml
    static constexpr float WATER_SPECIFIC_HEAT = 4.18f; // J/(g·°C)

    const char *LOG_TAG = "Heater";
    static void loopTask(void *arg);

    friend class HeaterCoordinator;
};

#endif // HEATER_H
