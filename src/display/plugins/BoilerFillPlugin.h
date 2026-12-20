#ifndef BOILERFILLPLUGIN_H
#define BOILERFILLPLUGIN_H

#include <atomic>
#include <cstdint>
#include <display/core/Plugin.h>

class BoilerFillPlugin : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    enum class Request { None, Startup, AfterSteam };
    bool pressureFill() const;
    bool allowed() const;
    void fail(const char *reason);
    Controller *controller = nullptr;
    std::atomic<Request> pending{Request::None};
    Request waiting = Request::None;
    uint32_t waitingSince = 0;
};

#endif
