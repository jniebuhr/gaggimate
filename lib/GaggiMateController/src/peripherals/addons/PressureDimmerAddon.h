#ifndef PRESSUREDIMMERADDON_H
#define PRESSUREDIMMERADDON_H

#include <Arduino.h>
#include <ExtensionIOXL9555.hpp>
#include <SoftWire.h>
#include <Wire.h>
#include <array>
#include <atomic>
#include <freertos/semphr.h>
#include <peripherals/Adc.h>

// Retrofits pressure sensing (ADS1115) and pump dimming (zero-cross + triac), all wired to a TCA9555.
class PressureDimmerAddon : public Adc {
  public:
    PressureDimmerAddon(uint8_t addr, uint8_t sda, uint8_t scl, uint8_t interrupt, TwoWire &bus);
    void setup() override;
    void registerCallback(ads_callback_t callback) override { _callback = std::move(callback); }
    void setBusMutex(SemaphoreHandle_t mutex) { _busMutex = mutex; }
    void setPower(int power) { _power = power; } // 0..100, share of mains waves passed to the pump
    void report();

  private:
    void loop();
    void serviceInterrupt();
    void updateOutput();
    void updateInputs();
    void setLine(uint8_t pin, bool high);
    uint8_t readSda();
    bool startAdc();
    void readAdc();
    void clearAdcBus();

    ExtensionIOXL9555 _io;
    SoftWire _adcBus{0, 0};
    std::array<char, 8> _txBuffer{};
    std::array<char, 8> _rxBuffer{};
    SemaphoreHandle_t _busMutex = nullptr;
    ads_callback_t _callback;
    uint8_t _interrupt;

    std::atomic<int> _power{0};
    int _accumulator = 0;
    bool _outputOn = false;
    bool _zeroCross = false;
    int64_t _lastWaveUs = 0;

    uint8_t _port0Config = 0xFF;
    bool _adcReady = false;
    bool _sdaLow = false;
    bool _busError = false;

    uint32_t _samples = 0;
    uint32_t _zeroCrossings = 0;
    uint32_t _waves = 0;
    uint32_t _errors = 0;
    int64_t _reportAt = 0;

    const char *LOG_TAG = "PressureDimmerAddon";
    static void onInterrupt(void *arg);
    static void loopTask(void *arg);
    xTaskHandle taskHandle = nullptr;
};

#endif // PRESSUREDIMMERADDON_H
