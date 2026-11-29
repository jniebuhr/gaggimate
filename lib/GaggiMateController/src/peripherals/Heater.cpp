#include "Heater.h"
#include "HeatUpBoost.h"
#include "HeaterCoordinator.h"
#include <Arduino.h>
#include <algorithm>
#include <cmath>

Heater::Heater(TemperatureSensor *sensor, uint8_t heaterPin, const heater_error_callback_t &error_callback,
               const pid_result_callback_t &pid_callback, const heater_autotune_fail_callback_t &autotune_fail_callback)
    : sensor(sensor), heaterPin(heaterPin), taskHandle(nullptr), error_callback(error_callback), pid_callback(pid_callback),
      autotune_fail_callback(autotune_fail_callback) {

    simplePid = std::make_unique<SimplePID>(&output, &controlTemperature, &setpoint);
    simplePid->setDerivativeInput(&temperature); // D damps the measured temperature, P/I act on the prediction
    autotuner = std::make_unique<Autotune>();
}

void Heater::setup() {
    pinMode(heaterPin, OUTPUT);
    setupPid();
    xTaskCreate(loopTask, "Heater::loop", configMINIMAL_STACK_SIZE * 4, this, 1, &taskHandle);
}

void Heater::setupPid() {
    simplePid->setSamplingFrequency(TUNER_OUTPUT_SPAN / 1000.0f);
    simplePid->setCtrlOutputLimits(0.0f, TUNER_OUTPUT_SPAN);
    simplePid->activateSetPointFilter(false);
    simplePid->activateFeedForward(false);
    simplePid->reset();
}

void Heater::setupAutotune(int testTimeSec, int windowSize, int heaterWattage) {
    // SIMC rebuild: first BLE arg = test-duration seconds (see Autotune.h),
    // not legacy phase-margin aggressiveness. Slope threshold + confirmation
    // count owned by Autotune.h defaults (0.1 °C/s, 5 confirms) — quantisation
    // resilience. Wattage stashed for loopAutotune → combinedKff = 1000 / W.
    autotuner->setWindowsize(windowSize > 0 ? windowSize : 6);
    autotuner->setTimeOut(static_cast<float>(testTimeSec > 0 ? testTimeSec : 120));
    autotuneHeaterWattage = heaterWattage > 0 ? heaterWattage : 0;
    autotuner->reset();
}

void Heater::loop() {
    // Every tick, heating or not: a flush while the heater is off still counts towards the integral pause.
    recordFlow();

    if (!sensor->isErrorState() && autotuning) {
        loopAutotune();
        return;
    }

    if (sensor->isErrorState() || setpoint <= 0.0f) {
        simplePid->setMode(SimplePID::Control::manual);
        requestOutput(false);
        output = 0.0f; // the PID no longer writes it: left alone, the next wake-up and the display see the old duty
        temperature = sensor->read();
        controlTemperature = temperature;
        std::lock_guard<std::mutex> lock(lagMutex);
        predictor.reset(); // heat in flight is no longer tracked while off; start clean on re-enable
        predictorPrimed = false;
        return;
    }
    simplePid->setMode(SimplePID::Control::automatic);

    loopPid();
}

void Heater::setSetpoint(float setpoint) {
    if (this->setpoint != setpoint) {
        this->setpoint = setpoint;
        ESP_LOGV(LOG_TAG, "Set setpoint %f°C", setpoint);
    }
}

void Heater::setTunings(float Kp, float Ki, float Kd) {
    if (simplePid->getKp() != Kp || simplePid->getKi() != Ki || simplePid->getKd() != Kd) {
        simplePid->setControllerPIDGains(Kp, Ki, Kd, 0.0f);
        simplePid->reset();
        ESP_LOGV(LOG_TAG, "Set tunings to Kp: %f, Ki: %f, Kd: %f", Kp, Ki, Kd);
    }
}

void Heater::stop() {
    autotuning = false;
    setSetpoint(0.0f);
    requestOutput(false); // cut the relay now instead of on the heater task's next tick
}

void Heater::setThermalFeedforward(float *pumpFlowPtr, float incomingWaterTemp, int *valveStatusPtr) {
    pumpFlowRate = pumpFlowPtr;
    valveStatus = valveStatusPtr;
    this->incomingWaterTemp = incomingWaterTemp;

    ESP_LOGI(LOG_TAG, "Thermal feedforward setup - incoming water temp: %.1f°C, valve tracking: %s", incomingWaterTemp,
             valveStatusPtr ? "enabled" : "disabled");
    ESP_LOGI(LOG_TAG, "Feedforward will be %s based on Kff value (currently %.3f)", combinedKff > 0.0f ? "ENABLED" : "DISABLED",
             combinedKff);
}

void Heater::setFeedforwardScale(float combinedKff) {
    this->combinedKff = combinedKff;
    ESP_LOGI(LOG_TAG, "Combined feedforward gain (Kff) set to: %.3f output units per watt", combinedKff);
}

void Heater::setLagCompensation(const HeaterLagSettings &lag) {
    std::lock_guard<std::mutex> lock(lagMutex);
    simplePid->setDerivativeFilterTime(lag.derivativeFilterS);
    simplePid->setIntegralZone(lag.integralZoneC);
    integralZoneActive = lag.integralZoneC > 0.0f;
    integralHoldTailMs = lag.sensorDeadTimeS > 0.0f ? static_cast<uint32_t>(lag.sensorDeadTimeS * 1000.0f) : 0;
    if (!integralZoneActive)
        simplePid->setIntegralHold(false);
    predictor.configure(lag.modelHeaterW, lag.modelHeatRate, lag.sensorDeadTimeS, incomingWaterTemp, lag.waterDeadTimeS);
    predictor.seedLoss(lag.modelLossW);
    predictor.setValveDump(lag.valveDumpMl);
    ESP_LOGI(LOG_TAG,
             "Lag compensation: D filter %.1fs, I zone %.2f°C, dead time %.1fs, predictor %s (%.0fW, %.3f°C/s, water %.1fs)",
             lag.derivativeFilterS, lag.integralZoneC, lag.sensorDeadTimeS, predictor.isEnabled() ? "on" : "off",
             lag.modelHeaterW, lag.modelHeatRate, predictor.getWaterDeadTime());
}

float Heater::getLearnedLossWatts() {
    std::lock_guard<std::mutex> lock(lagMutex);
    return predictor.isEnabled() ? predictor.getLossWatts() : 0.0f;
}

void Heater::recordFlow() {
    const float flow = pumpFlowRate != nullptr ? *pumpFlowRate : 0.0f;
    // Measured flow where the board has it (Pro); otherwise the pump running means water is entering the boiler.
    const bool flowing = pumpFlowRate != nullptr ? flow > 0.01f : (pumpPower != nullptr && *pumpPower > 0.0f);
    const uint32_t now = millis();

    std::lock_guard<std::mutex> lock(lagMutex);
    waterFlowing = flowing;
    if (flowing) {
        lastFlowMs = now;
        flowSeen = true;
    }
    // Add up the predictor's inputs over this tick (ticks are 10 ms; a longer gap, e.g. after autotune, counts once).
    const float tickMs = lastInputMs != 0 ? std::min(static_cast<float>(now - lastInputMs), 100.0f) : 0.0f;
    lastInputMs = now;
    inputIntervalMs += tickMs;
    if (elementOn)
        elementOnMs += tickMs;
    if (pumpFlowRate != nullptr && flow > 0.01f) {
        waterMl += flow * tickMs / 1000.0f;
        // No valve state known: count it as through the valve, as before.
        if (valveStatus == nullptr || *valveStatus != 0)
            valveFlowSeen = true;
    }
    // Without measured flow (Standard boards) any pump running counts: the boost can't tell a flush from pump assist
    // there, and holding it back after either is the safe side.
    if (pumpFlowRate != nullptr ? flow > HeatUpBoost::FLUSH_FLOW : flowing) {
        lastFlushMs = now;
        flushSeen = true;
    }
}

void Heater::resetPredictorInputs() {
    inputIntervalMs = 0.0f;
    elementOnMs = 0.0f;
    waterMl = 0.0f;
    valveFlowSeen = false;
}

// Caller holds lagMutex (loopPid keeps it through the PID update, so one configuration applies to the whole step).
void Heater::updateLagCompensation() {
    const uint32_t now = millis();
    if (integralZoneActive) {
        // Pause the integral while fresh water flows and until its effect has reached the sensor: the error in
        // that window is the (stale) flush, not a steady-state offset the integral should learn.
        simplePid->setIntegralHold(waterFlowing || (flowSeen && now - lastFlowMs < integralHoldTailMs));
    }

    if (!predictor.isEnabled() || !predictorPrimed) {
        // Off, or (re)starting: time the first step from now and drop inputs gathered before it.
        predictorPrimed = predictor.isEnabled();
        lastPredictorMs = now;
        resetPredictorInputs();
        if (!predictorPrimed) {
            controlTemperature = temperature;
            return;
        }
    } else if (now - lastPredictorMs >= static_cast<uint32_t>(TUNER_OUTPUT_SPAN)) {
        // One step per PWM window, from what the element and the water actually did over it.
        const float dt = static_cast<float>(now - lastPredictorMs) / 1000.0f;
        lastPredictorMs = now;
        const float duty = inputIntervalMs > 0.0f ? elementOnMs / inputIntervalMs : output / TUNER_OUTPUT_SPAN;
        predictor.update(dt, duty, waterMl / dt, temperature, setpoint, valveFlowSeen);
        resetPredictorInputs();
    }
    controlTemperature = temperature + predictor.getCorrection();
}

void Heater::autotune(int testTimeSec, int windowSize, int heaterWattage) {
    {
        // The predictor doesn't run during autotune, so heat and water from before it would still be in its history
        // afterwards, long after their delays have passed. Start clean once the PID takes over again.
        std::lock_guard<std::mutex> lock(lagMutex);
        predictor.reset();
        predictorPrimed = false;
    }
    setupAutotune(testTimeSec, windowSize, heaterWattage);
    autotuning = true;
}

void Heater::loopPid() {
    softPwm(TUNER_OUTPUT_SPAN);
    temperature = sensor->read();
    // One lag configuration for the whole step: a settings update from the comms task waits until the predictor
    // correction, PID update and boost decision are done.
    std::lock_guard<std::mutex> lock(lagMutex);
    updateLagCompensation();

    // Calculate and set disturbance feedforward BEFORE PID update
    // Only apply thermal feedforward when Kf>0, valve is open, and water is flowing
    if (combinedKff > 0.0f && pumpFlowRate && *pumpFlowRate > 0.01f && valveStatus && *valveStatus != 0) {
        float currentFlowRate = *pumpFlowRate; // Use raw flow rate for fast response
        float disturbanceGain = calculateDisturbanceFeedforwardGain();

        // Apply smoothed temperature-based safety scaling
        float tempError = temperature - setpoint;
        float rawSafetyFactor = calculateSafetyScaling(tempError);

        // Smooth safety factor transitions to reduce oscillations
        const float safetyAlpha = 0.85f; // Faster response for quicker feedforward
        float safetyFactor = safetyAlpha * rawSafetyFactor + (1.0f - safetyAlpha) * lastSafetyFactor;
        lastSafetyFactor = safetyFactor;

        disturbanceGain *= safetyFactor;

        // Set the disturbance feedforward in SimplePID
        simplePid->setDisturbanceFeedforward(currentFlowRate, disturbanceGain);

    } else {
        simplePid->setDisturbanceFeedforward(0.0f, 0.0f);
    }

    // Now run PID with proper feedforward integrated (still under lagMutex, taken above).
    const bool pidUpdated = simplePid->update();
    // Far below the setpoint with no water about: full power (HeatUpBoost.h).
    if (pidUpdated && HeatUpBoost::active(predictor.isEnabled(), setpoint, controlTemperature, flushSeen, millis() - lastFlushMs))
        output = TUNER_OUTPUT_SPAN;

    if (pidUpdated) {
        plot(output, 1.0f, 1);
    }
}

void Heater::loopAutotune() {
    simplePid->setMode(SimplePID::Control::manual);
    autotuner->reset();
    long microseconds;
    long loopInterval = (static_cast<long>(TUNER_OUTPUT_SPAN) - 1L) * 1000L;
    while (autotuning && !autotuner->isFinished()) {
        microseconds = micros();
        // This loop blocks Heater::loop(), so keep the flow history (integral hold tail, boost) current here too.
        recordFlow();
        // Re-check sensor every iteration. Heater::loop entry gate sampled
        // once — mid-test fault would leave relay stuck at full power for
        // rest of window. Max31855Thermocouple::read() returns 0 on fault;
        // neither overtemp guard nor autotuner state machine detects it.
        if (sensor->isErrorState()) {
            output = 0.0f;
            autotuning = false;
            softPwm(TUNER_OUTPUT_SPAN);
            ESP_LOGE(LOG_TAG, "Autotune aborted: sensor fault mid-test");
            if (error_callback) {
                error_callback();
            }
            return;
        }
        temperature = sensor->read();
        output = 0.0f;
        if (autotuner->maxPowerOn) {
            output = TUNER_OUTPUT_SPAN;
        }
        ESP_LOGI(LOG_TAG, "Autotuner Cycle: Temperature=%.2f", temperature);
        autotuner->update(temperature, millis() / 1000.0f);
        while (autotuning && micros() - microseconds < loopInterval) {
            softPwm(TUNER_OUTPUT_SPAN);
            vTaskDelay(1 / portTICK_PERIOD_MS);
        }
        if (temperature > MAX_AUTOTUNE_TEMP) {
            output = 0.0f;
            autotuning = false;
            softPwm(TUNER_OUTPUT_SPAN);
            // Overtemp abort. Preserve NVS gains — skip pid_callback. Surface
            // as runaway so display drops machine into standby.
            ESP_LOGE(LOG_TAG, "Autotune aborted: temperature %.1f°C exceeds %.1f°C", temperature, MAX_AUTOTUNE_TEMP);
            if (error_callback) {
                error_callback();
            }
            return;
        }
    }
    output = 0.0f;
    softPwm(TUNER_OUTPUT_SPAN);
    if (!autotuning.exchange(false)) {
        ESP_LOGW(LOG_TAG, "Autotune aborted by safety stop");
        return;
    }

    if (autotuner->isTimedOut()) {
        // Reaction/inflection never detected in window. Keep NVS PID — never
        // call pid_callback with zeros (#672 crash). Use dedicated
        // autotune-fail callback (→ ERROR_CODE_AUTOTUNE_TIMEOUT) so display
        // doesn't mistake it for runaway + force pump/valve off.
        // getTimeOut() = configured window. getSystemDelay() only set on
        // success path — reads 0 here.
        ESP_LOGW(LOG_TAG, "Autotune timed out (no inflection within %.1f s) — gains preserved", autotuner->getTimeOut());
        if (autotune_fail_callback) {
            autotune_fail_callback();
        }
        return;
    }

    // Disturbance feedforward (output units per watt of heat loss). With
    // TUNER_OUTPUT_SPAN=1000 and a known heater wattage, "1 watt of
    // compensation maps to (1000 / wattage) PWM duty units". 0 when wattage
    // wasn't supplied — preserves prior no-disturbance-FF behaviour.
    // Variable name avoids shadowing the Heater member combinedKff (Sonar
    // cpp:S1117).
    const float kffFromWattage = autotuneHeaterWattage > 0 ? TUNER_OUTPUT_SPAN / static_cast<float>(autotuneHeaterWattage) : 0.0f;

    pid_callback(autotuner->getKp() * 1000.0f, autotuner->getKi() * 1000.0f, autotuner->getKd() * 1000.0f, kffFromWattage);

    setTunings(autotuner->getKp() * 1000.0f, autotuner->getKi() * 1000.0f, autotuner->getKd() * 1000.0f);
    setFeedforwardScale(kffFromWattage);

    ESP_LOGI(LOG_TAG, "Autotuning finished: Kp=%.4f, Ki=%.4f, Kd=%.4f, Kff=%.4f", autotuner->getKp() * 1000.0f,
             autotuner->getKi() * 1000.0f, autotuner->getKd() * 1000.0f, kffFromWattage);
    // Setpoint-FF (SIMC's 1/k') logged for diagnostics — currently unrouted
    // (SimplePID gainFF stays 0); useful for sanity-checking the identifier
    // without affecting the runtime FF path that uses kffFromWattage above.
    ESP_LOGI(LOG_TAG, "SIMC params: L=%.2fs k'=%.4f°C/s tau2=%.2fs fc=%.4fHz wattage=%dW setpoint_FF=%.2f",
             autotuner->getSystemDelay(), autotuner->getSystemGain(), autotuner->getSystemTau2(), autotuner->getCrossoverFreq(),
             autotuneHeaterWattage, autotuner->getKff() * 1000.0f);
}

float Heater::softPwm(uint32_t windowSize) {
    // software PWM timer
    unsigned long msNow = millis();
    if (msNow - windowStartTime >= windowSize) {
        windowStartTime = msNow;
    }
    float optimumOutput = output;

    requestOutput(static_cast<unsigned long>(optimumOutput) > (msNow - windowStartTime));
    return optimumOutput;
}

void Heater::requestOutput(bool on) {
    if (coordinator != nullptr)
        coordinator->request(this, on);
    else
        writeOutput(on);
}

void Heater::writeOutput(bool on) {
    elementOn = on;
    digitalWrite(heaterPin, on ? HIGH : LOW);
}

void Heater::plot(float optimumOutput, float outputScale, uint8_t everyNth) {
    if (plotCount >= everyNth) {
        plotCount = 1;
        ESP_LOGI(LOG_TAG, "PID Plot: output=%.2f, input=%.2f, setpoint=%.2f", optimumOutput * outputScale, temperature, setpoint);
    } else
        plotCount++;
}

float Heater::calculateDisturbanceFeedforwardGain() {
    if (combinedKff <= 0.0f || !pumpFlowRate || *pumpFlowRate <= 0.01f) {
        return 0.0f;
    }

    float currentFlowRate = *pumpFlowRate; // Use raw flow rate for fast response

    // Calculate temperature difference (target - incoming water temperature)
    float tempDelta = setpoint - incomingWaterTemp;
    if (tempDelta <= 0.0f)
        return 0.0f;

    // Calculate thermal power needed per ml/s of flow (Watts per ml/s)
    float powerPerFlowRate = WATER_DENSITY * WATER_SPECIFIC_HEAT * tempDelta + (heatLossWatts / currentFlowRate);
    powerPerFlowRate /= heaterEfficiency;

    // Apply combined Kff directly (output units per watt)
    float gainPerFlowRate = powerPerFlowRate * combinedKff;

    return gainPerFlowRate;
}

float Heater::calculateSafetyScaling(float tempError) {
    // tempError = temperature - setpoint
    // Use smoother, less aggressive safety scaling to reduce oscillations
    if (tempError > 1.0f) {
        return 0.0f; // No FF if more than 1.0°C above setpoint
    } else if (tempError >= 0.0f) {
        // Gradual reduction: 100% at 0°C error, 70% at +1.0°C error
        return 0.7f + 0.3f * (1.0f - tempError / 1.0f);
    } else if (tempError > -1.0f) {
        // Scale from 70% to 100% as temperature drops below setpoint
        return 0.7f + 0.3f * std::abs(tempError) / 1.0f;
    } else {
        return 1.0f; // Full FF when more than 1.0°C below setpoint
    }
}

void Heater::loopTask(void *arg) {
    TickType_t lastWake = xTaskGetTickCount();
    auto *heater = static_cast<Heater *>(arg);
    while (true) {
        heater->loop();
        xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(10));
    }
}
