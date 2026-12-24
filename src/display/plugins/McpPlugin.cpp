#if !defined(GAGGIMATE_SIM) && !defined(GAGGIMATE_HEADLESS)
#include "McpPlugin.h"
#include "McpHandler.h"
#include <display/core/PluginManager.h>

void McpPlugin::setup(Controller *controller, PluginManager *pluginManager) {
    // Keep /api/mcp available for activation while /mcp is disabled. The server owns the handler.
    pluginManager->on("webui:server:register", [controller](const Event &event) {
        if (auto *server = event.getPointer<AsyncWebServer>("server"))
            server->addHandler(new McpHandler(controller));
    });
}
#endif
