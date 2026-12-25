#ifndef LOCAL_OTA_STATE_H
#define LOCAL_OTA_STATE_H

#include <algorithm>
#include <cstdint>
#include <vector>

// Reservation gate shared by Controller process-start checks and local OTA staging.
// Kept independent so native tests can exercise the admission rules directly.
class LocalOtaReservationGate {
  public:
    bool tryReserve(bool activeProcess, bool autotuning) {
        if (activeProcess || autotuning || reserved)
            return false;
        reserved = true;
        return true;
    }

    bool isReserved() const { return reserved; }

    void setReserved(bool value) { reserved = value; }

    void release() { reserved = false; }

    bool canStartProcess(bool activeProcess, bool updating, bool autotuning) const {
        return !activeProcess && !reserved && !updating && !autotuning;
    }

  private:
    bool reserved = false;
};

// Ownership state for one local OTA upload request. Rejected requests are tracked
// separately so their completion/disconnect paths cannot release the active upload's
// reservation or promoted controller file.
class LocalOtaUploadState {
  public:
    using RequestId = uintptr_t;

    bool hasActive() const { return activeRequest != 0; }

    bool isActive(RequestId id) const { return activeRequest == id; }

    bool isRejected(RequestId id) const {
        return std::find(rejectedRequests.begin(), rejectedRequests.end(), id) != rejectedRequests.end();
    }

    void reject(RequestId id) {
        if (!isRejected(id))
            rejectedRequests.push_back(id);
    }

    void clearRejected(RequestId id) {
        auto it = std::find(rejectedRequests.begin(), rejectedRequests.end(), id);
        if (it != rejectedRequests.end())
            rejectedRequests.erase(it);
    }

    bool conflict(bool updating, bool pendingRestart, bool controllerPending) const {
        return updating || pendingRestart || controllerPending || reserved;
    }

    bool canAccept(RequestId id, bool updating, bool pendingRestart, bool controllerPending) const {
        return !hasActive() && !isRejected(id) && !conflict(updating, pendingRestart, controllerPending);
    }

    void accept(RequestId id) { activeRequest = id; }

    void completeActive() { activeRequest = 0; }

    void markReserved() { reserved = true; }

    bool isReserved() const { return reserved; }

    void releaseReservation() { reserved = false; }

    void markPromoted() { promotedControllerFile = true; }

    bool isPromoted() const { return promotedControllerFile; }

    // Clears the active request and promoted-file ownership; reservation release is
    // performed separately by releaseLocalOtaReservation().
    void cleanupActive() {
        activeRequest = 0;
        promotedControllerFile = false;
    }

  private:
    RequestId activeRequest = 0;
    std::vector<RequestId> rejectedRequests;
    bool reserved = false;
    bool promotedControllerFile = false;
};

#endif // LOCAL_OTA_STATE_H
