#include "PressureDimmerAddon.h"
#include <peripherals/SharedI2CBus.h>

using IO = ExtensionIOXL9555;

static constexpr uint8_t PIN_SDA = IO::IO0;
static constexpr uint8_t PIN_SCL = IO::IO1;
static constexpr uint8_t PIN_ALERT = IO::IO2;
static constexpr uint8_t PIN_ZERO_CROSS = IO::IO5;
static constexpr uint8_t TRIAC_MASK = 1u << (IO::IO10 - IO::IO8);

static constexpr uint8_t ADS_ADDRESS = 0x48;
static constexpr uint8_t ADS_CONFIG[] = {0x01, 0xC0, 0x63}; // continuous AIN0 against GND, +-6.144 V, 64 SPS, no comparator
static constexpr uint32_t SAMPLE_PERIOD_US = 16000;         // about one 64 SPS conversion, so 50/60 Hz pump ripple averages out
static constexpr int64_t MIN_WAVE_US = 14000;               // above a 50 Hz half wave, below a 60 Hz full wave
static constexpr int64_t ZERO_CROSS_TIMEOUT_US = 100000;
static constexpr int64_t REPORT_INTERVAL_US = 10000000;

static PressureDimmerAddon *instance = nullptr;

PressureDimmerAddon::PressureDimmerAddon(uint8_t addr, uint8_t sda, uint8_t scl, uint8_t interrupt, TwoWire &bus)
    : _interrupt(interrupt) {
    // The expander keeps its outputs through a controller reset, so switch the triac off right away.
    if (!_io.init(bus, sda, scl, addr) || _io.writePort(IO::PORT1, 0) != 0 ||
        _io.configPort(IO::PORT1, static_cast<uint8_t>(~TRIAC_MASK)) != 0)
        ESP_LOGE(LOG_TAG, "Could not switch the pump output off");
}

void PressureDimmerAddon::setup() {
    instance = this;
    // ADC lines are pulled up to 5 V: latches stay low and the direction bits drive them open-drain.
    _io.writePort(IO::PORT0, 0);
    _io.configPort(IO::PORT0, _port0Config);
    _io.setPinEvent(PIN_ZERO_CROSS, HIGH, [](void *arg) { static_cast<PressureDimmerAddon *>(arg)->_zeroCross = true; }, this);
    _io.setPinEvent(PIN_SDA, LOW, [](void *arg) { static_cast<PressureDimmerAddon *>(arg)->_sdaLow = true; }, this);
    // ALERT idles high, so a low reading means the expander read itself failed.
    _io.setPinEvent(PIN_ALERT, LOW, [](void *arg) { static_cast<PressureDimmerAddon *>(arg)->_busError = true; }, this);

    _adcBus.setTxBuffer(_txBuffer.data(), _txBuffer.size());
    _adcBus.setRxBuffer(_rxBuffer.data(), _rxBuffer.size());
    _adcBus.setReadScl([](const SoftWire *) -> uint8_t { return HIGH; }); // the ADS1115 never stretches the clock
    _adcBus.setReadSda([](const SoftWire *) { return instance->readSda(); });
    _adcBus.setSetSclHigh([](const SoftWire *) { instance->setLine(PIN_SCL, true); });
    _adcBus.setSetSclLow([](const SoftWire *) { instance->setLine(PIN_SCL, false); });
    _adcBus.setSetSdaHigh([](const SoftWire *) { instance->setLine(PIN_SDA, true); });
    _adcBus.setSetSdaLow([](const SoftWire *) { instance->setLine(PIN_SDA, false); });
    _adcBus.setTimeout_ms(100);
    _adcBus.setDelay_us(0); // each edge is an expander write, far slower than the ADC needs

    pinMode(_interrupt, INPUT_PULLUP);
    _reportAt = esp_timer_get_time();
    // Above the control loops: a late task would switch the triac in the middle of a wave.
    if (xTaskCreate(loopTask, "PressureDimmer", configMINIMAL_STACK_SIZE * 4, this, 5, &taskHandle) != pdPASS) {
        ESP_LOGE(LOG_TAG, "Could not start the addon task");
        return;
    }
    attachInterruptArg(_interrupt, onInterrupt, this, FALLING);
}

void IRAM_ATTR PressureDimmerAddon::onInterrupt(void *arg) {
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(static_cast<PressureDimmerAddon *>(arg)->taskHandle, &woken);
    portYIELD_FROM_ISR(woken);
}

void PressureDimmerAddon::loop() {
    const int64_t next = esp_timer_get_time() + SAMPLE_PERIOD_US;
    readAdc();
    do {
        serviceInterrupt();
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2));
    } while (esp_timer_get_time() < next);
}

// INT stays low until the expander inputs are read, so its level also covers edges seen while busy.
void PressureDimmerAddon::serviceInterrupt() {
    if (digitalRead(_interrupt) == LOW)
        updateInputs();
    updateOutput();
}

void PressureDimmerAddon::updateInputs() {
    SharedI2CBusGuard guard(_busMutex);
    _io.update();
}

void PressureDimmerAddon::updateOutput() {
    const int64_t now = esp_timer_get_time();
    const int power = _power;
    bool on = _outputOn;
    if (_zeroCross)
        ++_zeroCrossings;
    if (power <= 0) {
        on = false;
        _accumulator = 0;
    } else if (_zeroCross && now - _lastWaveUs >= MIN_WAVE_US) {
        _lastWaveUs = now;
        _accumulator += power;
        on = _accumulator >= 100;
        if (on) {
            _accumulator -= 100;
            ++_waves;
        }
    } else if (now - _lastWaveUs > ZERO_CROSS_TIMEOUT_US) {
        on = false;
    }
    _zeroCross = false;
    if (on == _outputOn)
        return;
    SharedI2CBusGuard guard(_busMutex);
    if (_io.writePort(IO::PORT1, on ? TRIAC_MASK : 0) == 0)
        _outputOn = on;
    else
        ++_errors;
}

void PressureDimmerAddon::setLine(uint8_t pin, bool high) {
    serviceInterrupt();
    const uint8_t next = high ? _port0Config | (1u << pin) : _port0Config & ~(1u << pin);
    if (next == _port0Config)
        return;
    SharedI2CBusGuard guard(_busMutex);
    if (_io.configPort(IO::PORT0, next) == 0)
        _port0Config = next;
    else
        _busError = true;
}

// Reading the port clears INT, so the pin events have to run here too or zero-crossings get lost.
uint8_t PressureDimmerAddon::readSda() {
    _sdaLow = false;
    updateInputs();
    return _sdaLow ? LOW : HIGH;
}

bool PressureDimmerAddon::startAdc() {
    _adcBus.beginTransmission(ADS_ADDRESS);
    _adcBus.write(ADS_CONFIG, sizeof(ADS_CONFIG));
    if (_adcBus.endTransmission() != 0)
        return false;
    // Leave the pointer on the conversion register so every later read is just two bytes.
    _adcBus.beginTransmission(ADS_ADDRESS);
    _adcBus.write(static_cast<uint8_t>(0x00));
    return _adcBus.endTransmission() == 0 && !_busError;
}

void PressureDimmerAddon::readAdc() {
    _busError = false;
    if (!_adcReady) {
        _adcReady = startAdc();
        if (!_adcReady) {
            ++_errors;
            clearAdcBus();
        }
        return;
    }
    if (_adcBus.requestFrom(ADS_ADDRESS, static_cast<uint8_t>(2)) != 2 || _busError) {
        ++_errors;
        _adcReady = false;
        clearAdcBus();
        return;
    }
    const uint8_t high = _adcBus.read();
    const uint8_t low = _adcBus.read();
    ++_samples;
    if (_callback)
        _callback(0, static_cast<int16_t>(high << 8 | low));
}

// Nine clocks with SDA released free an ADC that was interrupted in the middle of a byte.
void PressureDimmerAddon::clearAdcBus() {
    setLine(PIN_SDA, true);
    for (int i = 0; i < 9; ++i) {
        setLine(PIN_SCL, false);
        setLine(PIN_SCL, true);
    }
    _adcBus.stop();
}

// Runs on the main loop: logging can block long enough to miss a zero-crossing.
void PressureDimmerAddon::report() {
    const int64_t now = esp_timer_get_time();
    if (now - _reportAt < REPORT_INTERVAL_US)
        return;
    const float seconds = (now - _reportAt) / 1000000.0f;
    ESP_LOGI(LOG_TAG, "Pressure %.1f SPS, zero-cross %.1f/s, waves on %.1f/s, errors %lu", _samples / seconds,
             _zeroCrossings / seconds, _waves / seconds, static_cast<unsigned long>(_errors));
    _samples = _zeroCrossings = _waves = _errors = 0;
    _reportAt = now;
}

void PressureDimmerAddon::loopTask(void *arg) {
    auto *addon = static_cast<PressureDimmerAddon *>(arg);
    while (true)
        addon->loop();
}
