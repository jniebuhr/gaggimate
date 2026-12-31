#pragma once
#include <display/core/Plugin.h>

class McpPlugin final : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override {
        // The HTTP server dispatches MCP requests; the plugin has no polling work.
    }
};
