#include "ButtonHandler.h"

void ButtonHandler::setConfig(const Config &cfg) {
    std::lock_guard<std::mutex> guard(mutex);
    config = cfg;
}

void ButtonHandler::onRawState(uint8_t index, bool pressed, unsigned long now) {
    if (index >= BUTTON_COUNT)
        return;
    if (takeLinkUpState(index, pressed, now))
        return;
    std::vector<Pending> events;
    {
        std::lock_guard<std::mutex> guard(mutex);
        State &s = state[index];
        const bool comboCandidate = config.combo && index < COMBO_BUTTON;
        if (pressed) {
            if (comboCandidate) {
                State &other = state[1 - index];
                if (other.pending) { // both edges inside the window: one virtual third button
                    other.pending = false;
                    s.consumed = other.consumed = true;
                    comboActive = true;
                    press(COMBO_BUTTON, now, events);
                } else {
                    s.pending = true; // hold back until the window passes (see loop)
                    s.pressedAt = now;
                }
            } else {
                press(index, now, events);
            }
        } else if (s.pending) { // tap shorter than the window: deliver both edges now
            s.pending = false;
            press(index, now, events);
            release(index, events);
        } else if (s.consumed) { // first release ends the combo, the other one is swallowed
            s.consumed = false;
            if (comboActive) {
                comboActive = false;
                release(COMBO_BUTTON, events);
            }
        } else {
            release(index, events);
        }
    }
    emit(events);
}

void ButtonHandler::loop(unsigned long now) {
    std::vector<Pending> events;
    {
        std::lock_guard<std::mutex> guard(mutex);
        for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
            State &s = state[i];
            if (s.pending && now - s.pressedAt >= COMBO_WINDOW_MS) {
                s.pending = false;
                press(i, s.pressedAt, events);
            }
            if (s.logical && config.momentary && config.longPress[i] && !s.longFired && !s.clickFired &&
                now - s.pressedAt >= LONG_PRESS_MS) {
                s.longFired = true;
                events.push_back({i, Event::LONG_PRESS});
            }
        }
    }
    emit(events);
}

void ButtonHandler::press(uint8_t index, unsigned long now, std::vector<Pending> &out) {
    State &s = state[index];
    s.logical = true;
    s.pressedAt = now;
    s.longFired = false;
    s.clickFired = false;
    if (!config.momentary) {
        out.push_back({index, Event::PRESS});
    } else if (config.clickOnPress[index] || !config.longPress[index]) {
        s.clickFired = true;
        out.push_back({index, Event::CLICK});
    }
}

void ButtonHandler::release(uint8_t index, std::vector<Pending> &out) {
    State &s = state[index];
    if (!s.logical)
        return;
    s.logical = false;
    if (!config.momentary) {
        out.push_back({index, Event::RELEASE});
    } else if (s.longFired) {
        out.push_back({index, Event::LONG_PRESS_END});
    } else if (s.clickFired) {
        out.push_back({index, Event::CLICK_END});
    } else {
        out.push_back({index, Event::CLICK});
    }
}

void ButtonHandler::onLinkUp(unsigned long now) {
    std::lock_guard<std::mutex> guard(mutex);
    linkUpSeen = true;
    linkUpAt = now;
    for (State &s : state)
        s.awaitingReport = true;
}

// Returns true if the report was handled here and must not go through the edge logic. Every report of on inside the
// window counts as the state, not only the first: nobody flips a rocker within seconds of a link-up, so the window
// alone decides.
bool ButtonHandler::takeLinkUpState(uint8_t index, bool pressed, unsigned long now) {
    {
        std::lock_guard<std::mutex> guard(mutex);
        State &s = state[index];
        const bool inWindow = linkUpSeen && now - linkUpAt < LINK_UP_WINDOW_MS;
        // Silent through a whole window: the controller did not restart, and the report of a flip to off may have been
        // lost with the link, so the next on is a real flip.
        if (s.awaitingReport && !inWindow)
            s.foundOn = false;
        s.awaitingReport = false;
        if (!pressed || config.momentary) {
            s.foundOn = false;
            return false;
        }
        if (s.foundOn)
            return true;
        if (!inWindow)
            return false;
        s.foundOn = true;
        s.pending = false;
        if (s.consumed) // still part of a combo held through the restart: its release ends the combo as usual
            return true;
        s.logical = true; // so that turning it off is an ordinary release
    }
    emit({{index, Event::FOUND_ON}});
    return true;
}

void ButtonHandler::emit(const std::vector<Pending> &events) {
    if (!callback)
        return;
    for (const auto &e : events)
        callback(e.index, e.event);
}
