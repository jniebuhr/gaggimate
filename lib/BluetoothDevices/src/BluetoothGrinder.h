#pragma once
#include "BluetoothDevice.h"
#include "GrindProgress.h"
#include "GrinderSettings.h"

// A grinder: accepts recipe settings and reports what it currently runs with.
class BluetoothGrinder : public BluetoothDevice {
  public:
    static constexpr BluetoothDeviceType TYPE = BluetoothDeviceType::GRINDER;

    BluetoothGrinder *asGrinder() override { return this; }

    // Queues the set fields for transfer; drivers send them from update() once the link is ready.
    virtual bool applySettings(const GrinderSettings &settings) = 0;

    // Which settings the grinder can take over Bluetooth.
    virtual bool supportsGrindSize() const { return false; }
    virtual bool supportsRpm() const { return false; }
    virtual bool supportsFeedRpm() const { return false; }
    // The recipe dose (GrinderSettings::dose) is transferred as a value of its own, also without grind size or rpm.
    virtual bool supportsDose() const { return false; }
    // Range of the dose the grinder takes, in grams; 0 when it does not.
    virtual float getDoseMin() const { return 0.0f; }
    virtual float getDoseMax() const { return 0.0f; }

    // Grind by weight: the grinder runs to a target weight on its own scale. The calls may come from any task;
    // drivers hand them to update(). startGrindByWeight() returns false when the request is not sent (not capable,
    // not connected, target outside the dose range); a refusal by the grinder shows in getGrindProgress().
    virtual bool supportsGrindByWeight() const { return false; }
    virtual bool startGrindByWeight(float grams) {
        (void)grams;
        return false;
    }
    // Stops a running grind or cancels a start; harmless when nothing runs.
    virtual void stopGrind() {}
    virtual GrindProgress getGrindProgress() const { return GrindProgress{}; }

    // Last values reported by the grinder; fields it does not report stay unset.
    const GrinderSettings &getReportedSettings() const { return reportedSettings; }
    GrinderState getState() const { return state; }

  protected:
    explicit BluetoothGrinder(const DiscoveredDevice &device) : BluetoothDevice(device, TYPE) {}

    void setReportedSettings(const GrinderSettings &settings) { reportedSettings = settings; }
    void setState(GrinderState newState) { state = newState; }

  private:
    GrinderSettings reportedSettings;
    GrinderState state = GrinderState::UNKNOWN;
};
