#ifndef ADC_H
#define ADC_H

#include <cstdint>
#include <functional>

constexpr float ADC_STEP = 6.144f / 32767.0f;

using ads_callback_t = std::function<void(uint8_t, int)>; // channel, reading in ADC_STEP volts

class Adc {
  public:
    virtual ~Adc() = default;
    virtual void setup() = 0;
    virtual void registerCallback(ads_callback_t callback) = 0;
};

#endif // ADC_H
