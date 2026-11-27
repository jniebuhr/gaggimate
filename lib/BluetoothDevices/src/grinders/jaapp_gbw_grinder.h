#pragma once
#include "BluetoothDeviceRegistry.h"
#include "BluetoothGrinder.h"
#include "jaapp_gbw_protocol.h"
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

// Smart Grind By Weight (GBW) grinder, protocol jaapp-gbw. The grinder grinds to a target weight on its own scale and takes
// a profile dose (with optional grind size and rpm) that it shows on its PROFILE page. Capabilities come from its baseInfo,
// so nothing is offered before the handshake, for another device, or after the link is lost.
class JaappGbwGrinder : public BluetoothGrinder {
  public:
    explicit JaappGbwGrinder(const DiscoveredDevice &device);
    // Ends the link before the members the notification callback uses are destroyed.
    ~JaappGbwGrinder() override { clientCleanup(); }

    bool connect() override;
    void disconnect() override;
    bool isConnected() override;
    void update() override;

    // The recipe's dose, grind size and rpm become the grinder's Profile Dose and the grinder shows its PROFILE page.
    // Sent from update() when the grinder is on its READY screen or in a menu; the latest recipe wins.
    bool applySettings(const GrinderSettings &settings) override;
    bool supportsGrindSize() const override;
    bool supportsRpm() const override;
    bool supportsDose() const override;
    float getDoseMin() const override;
    float getDoseMax() const override;

    // The calls below are safe from any task: they hand over to update(), which owns the radio.
    bool supportsGrindByWeight() const override;
    bool startGrindByWeight(float grams) override;
    void stopGrind() override;
    GrindProgress getGrindProgress() const override;

  private:
    // One request is in flight at a time; responses carry no id, so the kind says which answer is expected.
    enum class InFlight : uint8_t { NONE, PROFILE_GET, PROFILE_SET, START, RESULT_GET };

    // Pending inbound messages are capped so a stalled update() cannot grow the queue without bound.
    static constexpr size_t INBOX_LIMIT = 16;

    NimBLERemoteCharacteristic *rxCharacteristic = nullptr;
    NimBLERemoteCharacteristic *txCharacteristic = nullptr;

    // Written by the NimBLE host task only.
    motto::FrameReassembler reassembler;
    // Handed from the NimBLE host task to update() under inboxMutex.
    std::mutex inboxMutex;
    std::vector<std::string> inbox;

    // Written by update(), read by any task under stateMutex.
    mutable std::mutex stateMutex;
    jgbw::Capabilities caps;
    GrindProgress progress;
    // Mirrors the radio state for other tasks, which must not ask NimBLE.
    std::atomic<bool> linkUp{false};
    // Requests from other tasks, sent by update(): grams in tenths (0 = none), and a stop.
    std::atomic<int> startTenths{0};
    std::atomic<bool> stopRequested{false};

    // Everything below belongs to the task that calls update().
    bool haveBaseInfo = false;
    bool ready = false; // baseInfo accepted and the first periodInfo received
    uint16_t sequence = 0;
    GrinderSettings pendingSettings;
    bool settingsDirty = false; // pendingSettings not yet turned into the wanted profile
    jgbw::ProfileTransfer transfer;
    jgbw::ProfileTransfer::Action profileAction = jgbw::ProfileTransfer::Action::NONE; // the one in flight, if any
    InFlight inFlight = InFlight::NONE;
    uint32_t requestSentAt = 0;
    bool resultBaselineSet = false;
    uint32_t lastResultSeq = 0;   // newest result seen, from a broadcast or a get
    uint32_t latestResultSeq = 0; // resultSeq of the last periodInfo
    bool resultGetNeeded = false;
    bool stopAfterStart = false; // a stop went out while a start was in flight: send it again once that is answered

    bool discoverCharacteristics();
    void resetLinkState();
    void onNotification(const uint8_t *data, size_t length);
    void handleMessage(const std::string &json);
    void handlePeriodInfo(const jgbw::Message &message);
    void handleResponse(const jgbw::Message &message);
    void applyWantedSettings();
    void sendNext();
    bool sendJson(const std::string &json);
    void updateReported(bool exists, const jgbw::Profile &profile);
    void setResult(const GrindResult &result);
    void releaseStopAfterStart();
};

class JaappGbwGrinderPlugin {
  public:
    static void apply() {
        BluetoothDeviceRegistry::getInstance()->registerDriver<JaappGbwGrinder>("plugin-jaapp-gbw", &JaappGbwGrinderPlugin::handles);
    }

  private:
    // Advertised as "jaapp-gbw"; the service UUID is not part of the advertisement. Boards on older firmware advertise
    // another name and speak another protocol, so they are not claimed.
    static bool handles(const DiscoveredDevice &device) { return jgbw::matchesDeviceName(device.getName()); }
};
