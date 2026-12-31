#ifndef BOILERFILLPLUGIN_H
#define BOILERFILLPLUGIN_H

#include <Arduino.h>
#include <atomic>
#include <display/core/Plugin.h>

struct Event;

class BoilerFillPlugin : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    enum class Refill { NONE, STARTUP, STEAM };

    void request(Refill refill);
    void stopAtPressure();
    void run(int durationMs, float pressureLimit, const String &profileId);

    Controller *controller = nullptr;
    std::atomic<Refill> pending{Refill::NONE};
    std::atomic<unsigned long> requestedAt{0};
};

#endif // BOILERFILLPLUGIN_H
