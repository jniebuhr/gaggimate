#pragma once
#if !defined(GAGGIMATE_SIM) && !defined(GAGGIMATE_HEADLESS)
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
namespace mcp {
struct Tool;
}
class Controller;
class McpHandler final : public AsyncWebHandler {
  public:
    explicit McpHandler(Controller *controller);
    bool canHandle(AsyncWebServerRequest *r) const override;
    bool isRequestHandlerTrivial() const override { return false; }
    void handleRequest(AsyncWebServerRequest *r) override;
    void handleBody(AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) override;

  private:
    bool authorized(AsyncWebServerRequest *r) const;
    void configure(AsyncWebServerRequest *r);
    const char *invoke(const mcp::Tool &tool, JsonObjectConst args, JsonObject data);
    bool saveAccess(const String &next, bool writeAccess);
    bool writes = false;
    Controller *controller;
    String token;
    int64_t windowStart = 0;
    unsigned calls = 0;
    bool ready = false;
};
#endif
