#ifndef BUTTONHANDLER_H
#define BUTTONHANDLER_H

#include <cstdint>
#include <functional>
#include <mutex>
#include <vector>

// Turns raw press/release edges from the controller board into button actions
class ButtonHandler {
  public:
    static constexpr uint8_t BUTTON_COUNT = 3;
    static constexpr uint8_t COMBO_BUTTON = 2; // index reported for brew + steam together
    static constexpr unsigned long LONG_PRESS_MS = 400;
    static constexpr unsigned long COMBO_WINDOW_MS = 200;
    static constexpr unsigned long LINK_UP_WINDOW_MS = 5000;

    enum class Event {
        PRESS,          // latching switch flipped on
        RELEASE,        // latching switch flipped off
        CLICK,          // momentary: normal action (on release, or on press when clickOnPress is set)
        LONG_PRESS,     // momentary: held for LONG_PRESS_MS
        CLICK_END,      // momentary: released after a click that fired on press
        LONG_PRESS_END, // momentary: released after a long press
        FOUND_ON,       // latching switch already on when the controller link came up: no action
    };

    struct Config {
        bool momentary = false;               // push buttons instead of latching switches
        bool combo = false;                   // detect brew + steam as COMBO_BUTTON
        bool longPress[BUTTON_COUNT] = {};    // a long-press action is configured for this button
        bool clickOnPress[BUTTON_COUNT] = {}; // fire CLICK on press instead of release
    };

    using Callback = std::function<void(uint8_t index, Event event)>;

    void setCallback(Callback cb) { callback = std::move(cb); }
    void setConfig(const Config &cfg);
    // Raw edge from the controller (index 0 = brew, 1 = steam). Safe to call from any task.
    void onRawState(uint8_t index, bool pressed, unsigned long now);
    // Emits deferred presses and long presses; call frequently (every ~50 ms).
    void loop(unsigned long now);
    // The controller link came up. A controller that has just started sends each switch's first read as a change, so a
    // latching switch left on would look like a fresh flip and wake the machine, switch to steam or start a shot. A
    // latching switch reported on within LINK_UP_WINDOW_MS of a link-up is therefore taken as already on (FOUND_ON), and
    // acts again only once it has been turned off.
    void onLinkUp(unsigned long now);

  private:
    struct Pending {
        uint8_t index;
        Event event;
    };
    struct State {
        bool logical = false;  // press delivered and not yet released
        bool pending = false;  // raw press held back for the combo window
        bool consumed = false; // raw release belongs to a combo, do not deliver
        bool longFired = false;
        bool clickFired = false;
        bool foundOn = false;        // reported on right after a link-up and not reported off since
        bool awaitingReport = false; // no report since the last link-up
        unsigned long pressedAt = 0;
    };

    void press(uint8_t index, unsigned long now, std::vector<Pending> &out);
    void release(uint8_t index, std::vector<Pending> &out);
    void emit(const std::vector<Pending> &events);
    bool takeLinkUpState(uint8_t index, bool pressed, unsigned long now);

    std::mutex mutex;
    Config config;
    Callback callback;
    State state[BUTTON_COUNT];
    bool comboActive = false;
    bool linkUpSeen = false;
    unsigned long linkUpAt = 0;
};

#endif // BUTTONHANDLER_H
