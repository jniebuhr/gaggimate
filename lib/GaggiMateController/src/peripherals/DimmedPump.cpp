#include "DimmedPump.h"

#include <ExtensionIOXL9555.hpp>
#include <GaggiMateController.h>

DimmedPump::DimmedPump(uint8_t ssr_pin, uint8_t sense_pin, PressureSensor *pressure_sensor, PressureControlRate controlRate)
    : _ssr_pin(ssr_pin), _sense_pin(sense_pin), _psm(_sense_pin, _ssr_pin, 100, FALLING, 1, 4), _pressureSensor(pressure_sensor),
      _controlRate(controlRate), _pressureController(pressureControlPeriodS(controlRate), &_ctrlPressure, &_ctrlFlow,
                                                     &_currentPressure, &_controllerPower, &_valveStatus) {
    _psm.set(0);
}

void DimmedPump::setup() {
    _cps = _psm.cps();
    ESP_LOGI("DimmedPump", "Detected ZC frequency: %dHz", _cps);
    if (_cps > 70) {
        _cps = _cps / 2;
        _psm.setDivider(2);
        ESP_LOGI("DimmedPump", "Detected 2 signals per wave, dividing down to %dHz", _cps);
    }
    xTaskCreate(loopTask, "DimmedPump::loop", configMINIMAL_STACK_SIZE * 4, this, 1, &taskHandle);
}

void DimmedPump::loop() {
    const int64_t now = esp_timer_get_time();
    const float elapsed = _lastUpdateUs ? (now - _lastUpdateUs) / 1000000.0f : pressureControlPeriodS(_controlRate);
    _lastUpdateUs = now;
    const bool fresh = _pressureSensor->consumeAverage();
    const float avgPressure = fresh ? _pressureSensor->getAveragedPressure() : 0.0f;
    const float sampleTime = _pressureSensor->getSampleTime();
    std::lock_guard<std::mutex> lock(_mutex);
    if (fresh)
        _currentPressure = avgPressure;
    updatePower(fresh, sampleTime, elapsed);
    _currentFlow = (_mode == ControlMode::POWER && _power == 0.0f) ? 0.0f : _pressureController.getPumpFlowRate();
}

void DimmedPump::setPower(float setpoint) {
    ESP_LOGV(LOG_TAG, "Setting power to %2f", setpoint);
    std::lock_guard<std::mutex> lock(_mutex);
    _mode = ControlMode::POWER;
    _power = std::clamp(setpoint, 0.0f, 100.0f);
    _controllerPower = _power; // Feed manual control back into pressure controller
    _ctrlFlow = 0.0f;
    _ctrlPressure = 0.0f;
    if (_power == 0.0f) {
        _currentFlow = 0.0f;
    }
    _psm.set(static_cast<int>(_binaryMode ? (_power > 0 ? 100.0f : 0.0f) : _power));
}

float DimmedPump::getCoffeeVolume() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pressureController.getCoffeeOutputEstimate();
}

float DimmedPump::getPumpFlow() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _currentFlow;
}

float DimmedPump::getPuckFlow() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pressureController.getCoffeeFlowRate();
}

float DimmedPump::getPuckResistance() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pressureController.getPuckResistance();
}

float DimmedPump::getPressureTarget() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _ctrlPressure;
}

float DimmedPump::getFlowTarget() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _ctrlFlow;
}

float DimmedPump::getPowerTarget() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _power;
}

float DimmedPump::getPumpedWater() {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pumpedWater;
}

void DimmedPump::tare() {
    std::lock_guard<std::mutex> lock(_mutex);
    _pumpedWater = 0.0f;
    _pressureController.tare();
    _pressureController.reset();
}

void DimmedPump::loopTask(void *arg) {
    auto *pump = static_cast<DimmedPump *>(arg);
    TickType_t lastWake = xTaskGetTickCount();
    uint8_t intervalIndex = 0;
    while (true) {
        pump->loop();
        xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(pressureControlIntervalMs(pump->_controlRate, intervalIndex)));
        intervalIndex = (intervalIndex + 1) % 3;
    }
}

void DimmedPump::updatePower(bool freshPressure, float sampleTime, float elapsed) {
    _pumpedWater += _currentFlow * elapsed;
    if (_mode == ControlMode::POWER) {
        _controllerPower = _power;
    }
    _pressureController.update(static_cast<PressureController::ControlMode>(_mode), freshPressure, sampleTime, elapsed);
    if (_mode != ControlMode::POWER) {
        // The floor is not fed back: below vane speed it moves no water, so the flow model keeps the raw output.
        const bool floor = (_ctrlPressure > 0.0f || _ctrlFlow > 0.0f) && _controllerPower < _minPower;
        _power = floor ? _minPower : _controllerPower;
    }
    if (_binaryMode) {
        int binaryPower = (_controllerPower > 0 || _ctrlPressure > 0 || _ctrlFlow > 0) ? 100 : 0;
        _psm.set(binaryPower);
    } else {
        _psm.set(static_cast<int>(_power));
    }
}

void DimmedPump::setFlowTarget(float targetFlow, float pressureLimit) {
    std::lock_guard<std::mutex> lock(_mutex);
    _mode = ControlMode::FLOW;
    _ctrlFlow = targetFlow;
    _ctrlPressure = pressureLimit;
    _pressureController.setPressureLimit(pressureLimit);
}

void DimmedPump::setPressureTarget(float targetPressure, float flowLimit) {
    std::lock_guard<std::mutex> lock(_mutex);
    _mode = ControlMode::PRESSURE;
    _ctrlFlow = flowLimit;
    _ctrlPressure = targetPressure;
    _pressureController.setFlowLimit(flowLimit);
}

void DimmedPump::setValveState(bool open) {
    std::lock_guard<std::mutex> lock(_mutex);
    _valveStatus = open;
}

void DimmedPump::setBinaryMode(bool binaryMode) {
    std::lock_guard<std::mutex> lock(_mutex);
    _binaryMode = binaryMode;
}

void DimmedPump::setMinPower(float minPower) {
    std::lock_guard<std::mutex> lock(_mutex);
    _minPower = std::isfinite(minPower) ? std::clamp(minPower, 0.0f, 100.0f) : 0.0f;
}

void DimmedPump::setPumpFlowCoeff(float oneBarFlow, float nineBarFlow) {
    std::lock_guard<std::mutex> lock(_mutex);
    _pressureController.setPumpFlowCoeff(oneBarFlow, nineBarFlow);
}

void DimmedPump::setPumpFlowPolyCoeffs(float a, float b, float c, float d) {
    std::lock_guard<std::mutex> lock(_mutex);
    _pressureController.setPumpFlowPolyCoeffs(a, b, c, d);
}

void DimmedPump::setPumpSlipPolyCoeffs(float a, float b, float c, float d) {
    std::lock_guard<std::mutex> lock(_mutex);
    _pressureController.setPumpSlipPolyCoeffs(a, b, c, d);
}

void DimmedPump::setGains(float commutationGain, float convergenceGain, float integralGain) {
    std::lock_guard<std::mutex> lock(_mutex);
    _pressureController.setGains(commutationGain, convergenceGain, integralGain);
}
