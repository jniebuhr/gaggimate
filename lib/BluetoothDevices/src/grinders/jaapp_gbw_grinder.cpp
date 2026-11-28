#include "jaapp_gbw_grinder.h"
#include <algorithm>
#include <cmath>

static const NimBLEUUID serviceUUID(jgbw::SERVICE_UUID);
static const NimBLEUUID rxCharacteristicUUID(jgbw::RX_CHARACTERISTIC_UUID);
static const NimBLEUUID txCharacteristicUUID(jgbw::TX_CHARACTERISTIC_UUID);

JaappGbwGrinder::JaappGbwGrinder(const DiscoveredDevice &device) : BluetoothGrinder(device) {}

bool JaappGbwGrinder::connect() {
    if (clientIsConnected()) {
        log("Already connected\n");
        return true;
    }

    log("Connecting to %s[%s]\n", getDeviceName().c_str(), getDeviceAddress().c_str());
    if (!clientConnect() || !discoverCharacteristics()) {
        clientCleanup();
        return false;
    }

    reassembler.reset();
    {
        std::lock_guard<std::mutex> lock(inboxMutex);
        inbox.clear();
    }
    resetLinkState();
    // The recipe that was set before the link came up goes out once the grinder has announced what it accepts.
    settingsDirty = pendingSettings.dose >= 0.0f;

    auto callback = [this](NimBLERemoteCharacteristic *, uint8_t *data, size_t length, bool) { onNotification(data, length); };
    if (!txCharacteristic->subscribe(true, callback)) {
        log("Subscribing to notifications failed\n");
        clientCleanup();
        return false;
    }
    // Every connection needs a fresh subscription and handshake before the grinder talks.
    if (!sendJson(jgbw::buildHandshakeRequest())) {
        log("Sending the handshake failed\n");
        clientCleanup();
        return false;
    }
    linkUp = true;
    log("Handshake sent\n");
    return true;
}

void JaappGbwGrinder::disconnect() {
    clientCleanup();
    rxCharacteristic = nullptr;
    txCharacteristic = nullptr;
    resetLinkState();
}

bool JaappGbwGrinder::isConnected() { return clientIsConnected(); }

// Forgets everything the grinder told about itself; the recipe that is wanted stays.
void JaappGbwGrinder::resetLinkState() {
    linkUp = false;
    startTenths = 0;
    stopRequested = false;
    stopAfterStart = false;
    haveBaseInfo = false;
    ready = false;
    transfer.reset();
    profileAction = jgbw::ProfileTransfer::Action::NONE;
    inFlight = InFlight::NONE;
    resultBaselineSet = false;
    lastResultSeq = 0;
    latestResultSeq = 0;
    resultGetNeeded = false;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        caps = jgbw::Capabilities();
        progress = GrindProgress();
    }
    setReportedSettings(GrinderSettings());
    setState(GrinderState::UNKNOWN);
}

bool JaappGbwGrinder::discoverCharacteristics() {
    NimBLERemoteService *service = clientGetService(serviceUUID);
    if (service == nullptr) {
        log("jaapp-gbw GATT service not found, grinder firmware too old?\n");
        return false;
    }
    rxCharacteristic = service->getCharacteristic(rxCharacteristicUUID);
    txCharacteristic = service->getCharacteristic(txCharacteristicUUID);
    if (rxCharacteristic == nullptr || txCharacteristic == nullptr) {
        log("RX or TX characteristic not found\n");
        return false;
    }
    if (!(rxCharacteristic->canWrite() || rxCharacteristic->canWriteNoResponse()) || !txCharacteristic->canNotify()) {
        log("RX is not writable or TX cannot notify\n");
        return false;
    }
    return true;
}

// Runs on the NimBLE host task: only reassemble and queue, parsing happens in update().
void JaappGbwGrinder::onNotification(const uint8_t *data, size_t length) {
    std::string message;
    if (!reassembler.feed(data, length, millis(), message)) {
        return;
    }
    std::lock_guard<std::mutex> lock(inboxMutex);
    if (inbox.size() >= INBOX_LIMIT) {
        inbox.erase(inbox.begin());
    }
    inbox.push_back(std::move(message));
}

void JaappGbwGrinder::update() {
    if (!isConnected()) {
        if (linkUp) {
            resetLinkState(); // the grinder went away: nothing it offered is valid any more
        }
        return;
    }
    std::vector<std::string> messages;
    {
        std::lock_guard<std::mutex> lock(inboxMutex);
        messages.swap(inbox);
    }
    for (const std::string &json : messages) {
        handleMessage(json);
    }

    // A stop goes out at once, also while another request waits for its answer or before the handshake is done.
    if (stopRequested.exchange(false)) {
        if (sendJson(jgbw::buildStopRequest())) {
            // The grinder may take a start that is still in flight after this stop: stop again once it is answered.
            stopAfterStart = stopAfterStart || inFlight == InFlight::START;
        } else {
            log("Sending stop failed, retrying\n");
            stopRequested = true;
        }
    }

    const uint32_t now = millis();
    if (inFlight != InFlight::NONE && now - requestSentAt > jgbw::RESPONSE_TIMEOUT_MS) {
        log("No answer from the grinder\n");
        if (inFlight == InFlight::PROFILE_GET || inFlight == InFlight::PROFILE_SET) {
            transfer.onTimeout(profileAction, now);
        } else if (inFlight == InFlight::START) {
            // Unknown whether the grinder took it: periodInfo tells (STARTING or GRINDING), the profile transfer stays held.
            {
                std::lock_guard<std::mutex> lock(stateMutex);
                progress.startError = "TIMEOUT";
            }
            releaseStopAfterStart();
        }
        inFlight = InFlight::NONE;
        profileAction = jgbw::ProfileTransfer::Action::NONE;
    }

    if (!ready) {
        return;
    }
    if (settingsDirty) {
        applyWantedSettings();
    }
    if (inFlight == InFlight::NONE) {
        sendNext();
    }
}

void JaappGbwGrinder::handleMessage(const std::string &json) {
    jgbw::Message message;
    if (!jgbw::parseMessage(json, message)) {
        log("Ignoring invalid message\n");
        return;
    }
    if (message.hasBaseInfo) {
        haveBaseInfo = message.caps.usable;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            caps = message.caps;
        }
        if (!message.caps.usable) {
            // Nothing is offered or sent until a usable baseInfo arrives again.
            ready = false;
            transfer.reset();
            inFlight = InFlight::NONE;
            profileAction = jgbw::ProfileTransfer::Action::NONE;
        }
        // Flags and limits may have changed: build the wanted profile again so no field goes out that is now refused.
        settingsDirty = pendingSettings.dose >= 0.0f;
        if (message.caps.usable) {
            log("Firmware %s (build %u), serial %s\n", message.firmwareVersion.c_str(), static_cast<unsigned>(message.releaseVersion),
                message.serialNumber.c_str());
        } else {
            log("Not a jaapp-gbw v%d grinder, ignoring it\n", jgbw::PROTO_VERSION);
        }
    }
    if (message.hasPeriodInfo) {
        handlePeriodInfo(message);
    }
    if (message.hasResultBroadcast) {
        setResult(message.result);
    }
    if (message.reply != jgbw::Reply::NONE) {
        handleResponse(message);
    }
}

void JaappGbwGrinder::handlePeriodInfo(const jgbw::Message &message) {
    if (!haveBaseInfo) {
        return;
    }
    const jgbw::PeriodInfo &period = message.period;
    if (!ready) {
        ready = true;
        log("Data channel ready\n");
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        progress.state = jgbw::toGrinderState(period.state);
        progress.leadIn = period.state == jgbw::DevState::STARTING;
        progress.weightValid = period.weightValid;
        progress.weight = period.weight;
        progress.target = period.target;
        progress.phase = period.phase;
        progress.blocked = period.blocked;
        progress.devState = jgbw::devStateName(period.state);
    }
    setState(jgbw::toGrinderState(period.state));
    transfer.onPeriod(period.state, period.profileRev, millis());

    // The first periodInfo only sets the baseline: a result from before this connection is not ours.
    latestResultSeq = period.resultSeq;
    if (!resultBaselineSet) {
        resultBaselineSet = true;
        lastResultSeq = period.resultSeq;
    } else if (period.resultSeq > lastResultSeq) {
        resultGetNeeded = true; // the broadcast was missed
    }
}

void JaappGbwGrinder::setResult(const GrindResult &result) {
    if (result.seq < lastResultSeq) {
        return; // older than a result already seen
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        progress.hasResult = true;
        progress.result = result;
    }
    log("Grind %u finished: %s, %.1f g of %.1f g\n", static_cast<unsigned>(result.seq), result.code.c_str(),
        static_cast<double>(result.finalWeight), static_cast<double>(result.target));
    lastResultSeq = result.seq;
    resultGetNeeded = false;
}

// The grinder's profile as reported settings: dose always, grind size and rpm when it has them.
void JaappGbwGrinder::updateReported(bool exists, const jgbw::Profile &profile) {
    GrinderSettings reported;
    if (exists) {
        reported.dose = static_cast<float>(profile.doseTenths) / 10.0f;
        if (profile.hasGrindSize()) {
            reported.grindSize = static_cast<float>(profile.grindSizeTenths) / 10.0f;
        }
        if (profile.hasRpm()) {
            reported.rpm = profile.rpm;
        }
    }
    setReportedSettings(reported);
}

void JaappGbwGrinder::handleResponse(const jgbw::Message &message) {
    const uint32_t now = millis();
    // The answer to a stop is not the answer to the request in flight.
    if (message.reply == jgbw::Reply::RUN && message.stopAccepted) {
        log("Stop accepted\n");
        return;
    }
    // Ignore a response whose object does not match the request in flight (a late answer after a timeout, for example).
    if (message.reply == jgbw::Reply::ERROR_OBJECT && inFlight != InFlight::NONE) {
        log("Request rejected: %s %s\n", message.errorCode.c_str(), message.errorMessage.c_str());
        if (inFlight == InFlight::PROFILE_GET || inFlight == InFlight::PROFILE_SET) {
            transfer.onProfileResponse(profileAction, false, false, jgbw::Profile(), message.errorCode, now);
        } else if (inFlight == InFlight::START) {
            transfer.onStartFailed();
            {
                std::lock_guard<std::mutex> lock(stateMutex);
                progress.startError = message.errorCode;
            }
            releaseStopAfterStart();
        } else if (inFlight == InFlight::RESULT_GET) {
            resultGetNeeded = false; // do not ask again until resultSeq moves
            lastResultSeq = latestResultSeq;
        }
        inFlight = InFlight::NONE;
        profileAction = jgbw::ProfileTransfer::Action::NONE;
        return;
    }

    switch (inFlight) {
    case InFlight::PROFILE_GET:
    case InFlight::PROFILE_SET: {
        if (message.reply != jgbw::Reply::PROFILE) {
            return;
        }
        const jgbw::ProfileTransfer::Action action = profileAction;
        inFlight = InFlight::NONE;
        profileAction = jgbw::ProfileTransfer::Action::NONE;
        const bool exists = message.success && message.hasProfile;
        transfer.onProfileResponse(action, exists, exists, message.profile, message.errorCode, now, message.changed);
        if (exists) {
            updateReported(true, message.profile);
            if (action == jgbw::ProfileTransfer::Action::SET) {
                log("Profile sent: %s\n", message.changed ? "stored" : "already up to date");
            }
        } else if (message.errorCode == "NOT_FOUND" && action == jgbw::ProfileTransfer::Action::GET) {
            updateReported(false, jgbw::Profile());
        } else {
            log("Profile %s refused: %s\n", action == jgbw::ProfileTransfer::Action::SET ? "write" : "read",
                message.errorCode.c_str());
        }
        return;
    }
    case InFlight::START:
        if (message.reply != jgbw::Reply::RUN) {
            return;
        }
        inFlight = InFlight::NONE;
        if (message.success) {
            transfer.onStartAccepted(now, message.leadInMs > 0 ? static_cast<uint32_t>(message.leadInMs) : 0);
            log("Start accepted\n");
        } else {
            transfer.onStartFailed();
            log("Start refused: %s\n", message.errorCode.c_str());
            std::lock_guard<std::mutex> lock(stateMutex);
            progress.startError = message.errorCode;
        }
        releaseStopAfterStart();
        return;
    case InFlight::RESULT_GET:
        if (message.reply != jgbw::Reply::RESULT) {
            return;
        }
        inFlight = InFlight::NONE;
        if (message.success && message.hasResult) {
            setResult(message.result);
        } else {
            resultGetNeeded = false; // NOT_FOUND or a failure: do not ask again until resultSeq moves
            lastResultSeq = latestResultSeq;
        }
        return;
    case InFlight::NONE:
    default:
        return;
    }
}

bool JaappGbwGrinder::applySettings(const GrinderSettings &settings) {
    pendingSettings = settings;
    settingsDirty = true;
    return linkUp && settings.dose >= 0.0f;
}

// Turns the recipe into the wanted profile now that the limits are known.
void JaappGbwGrinder::applyWantedSettings() {
    settingsDirty = false;
    jgbw::Capabilities current;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        current = caps;
    }
    jgbw::Profile profile;
    std::string dropped;
    const bool sendable = jgbw::profileFromSettings(pendingSettings, current, profile, dropped);
    if (!dropped.empty()) {
        log("Not sent to the grinder: %s\n", dropped.c_str());
    }
    if (sendable) {
        transfer.want(profile);
    } else {
        transfer.clearWanted();
    }
}

void JaappGbwGrinder::sendNext() {
    const uint32_t now = millis();
    const int tenths = startTenths.exchange(0);
    if (tenths > 0) {
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            progress.startError.clear();
        }
        transfer.onStartRequested(now);
        if (sendJson(jgbw::buildStartRequest(static_cast<float>(tenths) / 10.0f))) {
            inFlight = InFlight::START;
            requestSentAt = now;
        } else {
            log("Sending the start failed\n");
            transfer.onStartFailed();
            std::lock_guard<std::mutex> lock(stateMutex);
            progress.startError = "SEND_FAILED";
        }
        return;
    }
    if (resultGetNeeded) {
        if (sendJson(jgbw::buildResultGetRequest())) {
            inFlight = InFlight::RESULT_GET;
            requestSentAt = now;
        }
        return;
    }
    const jgbw::ProfileTransfer::Action action = transfer.next(now);
    if (action == jgbw::ProfileTransfer::Action::NONE) {
        return;
    }
    const std::string json = action == jgbw::ProfileTransfer::Action::GET ? jgbw::buildProfileGetRequest()
                                                                          : jgbw::buildProfileSetRequest(transfer.getWanted(), true);
    if (!sendJson(json)) {
        log("Sending a profile request failed\n");
        transfer.onTimeout(action, now);
        return;
    }
    transfer.onSent(action);
    profileAction = action;
    inFlight = action == jgbw::ProfileTransfer::Action::GET ? InFlight::PROFILE_GET : InFlight::PROFILE_SET;
    requestSentAt = now;
}

bool JaappGbwGrinder::supportsGrindSize() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && caps.grindSize;
}

bool JaappGbwGrinder::supportsRpm() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && caps.rpm;
}

bool JaappGbwGrinder::supportsDose() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && caps.profile;
}

float JaappGbwGrinder::getDoseMin() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && (caps.profile || caps.grindByWeight) ? caps.doseMin : 0.0f;
}

float JaappGbwGrinder::getDoseMax() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && (caps.profile || caps.grindByWeight) ? caps.doseMax : 0.0f;
}

bool JaappGbwGrinder::supportsGrindByWeight() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return linkUp && caps.usable && caps.grindByWeight;
}

bool JaappGbwGrinder::startGrindByWeight(float grams) {
    if (!supportsGrindByWeight()) {
        return false;
    }
    const int tenths = static_cast<int>(std::lround(static_cast<double>(grams) * 10.0));
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (tenths < std::lround(static_cast<double>(caps.doseMin) * 10.0) ||
            tenths > std::lround(static_cast<double>(caps.doseMax) * 10.0)) {
            return false;
        }
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        progress.startError.clear(); // the error of an earlier refused start is stale now
    }
    startTenths = tenths;
    return true;
}

void JaappGbwGrinder::stopGrind() {
    startTenths = 0; // a start that has not gone out yet is cancelled
    if (linkUp) {
        stopRequested = true;
    }
}

GrindProgress JaappGbwGrinder::getGrindProgress() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return progress;
}

void JaappGbwGrinder::releaseStopAfterStart() {
    if (stopAfterStart) {
        stopAfterStart = false;
        stopRequested = true;
    }
}

bool JaappGbwGrinder::sendJson(const std::string &json) {
    if (rxCharacteristic == nullptr || !isConnected()) {
        return false;
    }
    const size_t packetLength = motto::packetLengthForMtu(clientGetMTU());
    const std::vector<std::string> packets = motto::encodeFragments(json, sequence++, packetLength);
    if (packets.empty()) {
        return false;
    }
    // Acknowledged writes keep the fragments in order without extra flow control.
    const bool withResponse = rxCharacteristic->canWrite();
    for (const std::string &packet : packets) {
        if (!rxCharacteristic->writeValue(reinterpret_cast<const uint8_t *>(packet.data()), packet.size(), withResponse)) {
            return false;
        }
    }
    return true;
}
