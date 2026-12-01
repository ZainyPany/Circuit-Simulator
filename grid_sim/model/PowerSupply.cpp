#include "grid_sim/model/PowerSupply.hpp"

// Initializes the 4 bench supply channels (3 adjustable 0-9V channels + 1 fixed 5V channel)
// plus the shared GND (0V) reference output pin.
PowerSupply::PowerSupply() {
    auto addChannel = [&](const std::string& name, float initV, bool adjustable, bool enabled) {
        PowerChannel ch;
        ch.name = name;
        ch.voltage = initV;
        ch.minVoltage = 0.0f;
        ch.maxVoltage = 9.0f;
        ch.adjustable = adjustable;
        ch.enabled = enabled;
        ch.outputPin.reset(new Pin(Pin::Direction::Output, Pin::Role::Vcc, name + " Output"));
        channels.push_back(std::move(ch));
    };

    // 3 Adjustable channels + 1 Fixed 5V channel
    addChannel("CH1",    3.3f, true,  true);
    addChannel("CH2",    5.0f, true,  true);
    addChannel("CH3",    0.0f, true,  false);
    addChannel("5V FIX", 5.0f, false, true);

    gndPin.reset(new Pin(Pin::Direction::Output, Pin::Role::Gnd, "Power Supply GND (0V)"));
    updatePins();
}

// Returns the total number of power channels (4).
int PowerSupply::getChannelCount() const {
    return static_cast<int>(channels.size());
}

// Returns read-only state (name, voltage, adjustable, enabled) for channel `index` (0..3).
const PowerChannel& PowerSupply::getChannel(int index) const {
    return channels[static_cast<std::size_t>(index)];
}

// Flips channel `index` ON or OFF and refreshes all output pin voltages.
void PowerSupply::toggleChannel(int index) {
    if (index < 0 || index >= getChannelCount()) return;
    channels[static_cast<std::size_t>(index)].enabled =
        !channels[static_cast<std::size_t>(index)].enabled;
    updatePins();
}

// Explicitly sets channel `index` enabled or disabled and updates output pins.
void PowerSupply::setChannelEnabled(int index, bool on) {
    if (index < 0 || index >= getChannelCount()) return;
    channels[static_cast<std::size_t>(index)].enabled = on;
    updatePins();
}

// Sets an adjustable channel's voltage clamped to [0.0V, 9.0V] (ignored for the Fixed 5V channel).
void PowerSupply::setChannelVoltage(int index, float volts) {
    if (index < 0 || index >= getChannelCount()) return;
    PowerChannel& ch = channels[static_cast<std::size_t>(index)];
    if (!ch.adjustable) return;
    if (volts < ch.minVoltage) volts = ch.minVoltage;
    if (volts > ch.maxVoltage) volts = ch.maxVoltage;
    ch.voltage = volts;
    updatePins();
}

// Increments or decrements an adjustable channel's voltage by `delta` (e.g., +0.5V or -0.5V).
void PowerSupply::adjustVoltage(int index, float delta) {
    if (index < 0 || index >= getChannelCount()) return;
    PowerChannel& ch = channels[static_cast<std::size_t>(index)];
    if (!ch.adjustable) return;
    setChannelVoltage(index, ch.voltage + delta);
}

// Returns the clickable Output Pin for channel `index` (used for wiring and rendering).
Pin* PowerSupply::getChannelPin(int index) const {
    if (index < 0 || index >= getChannelCount()) return nullptr;
    return channels[static_cast<std::size_t>(index)].outputPin.get();
}

// Returns the clickable shared GND (0V) output Pin.
Pin* PowerSupply::getGndPin() const {
    return gndPin.get();
}

// Returns 5.0V if the Fixed 5V channel is ON, or 0.0V if it is OFF (powers board Switches/Buttons).
float PowerSupply::getFixed5VOutput() const {
    const PowerChannel& fixed = channels[FIXED_5V_INDEX];
    return fixed.enabled ? fixed.voltage : 0.0f;
}

// Syncs every channel's output Pin voltage with its enabled flag, and activates GND whenever any channel is ON.
void PowerSupply::updatePins() {
    bool anyChannelOn = false;
    for (std::size_t i = 0; i < channels.size(); ++i) {
        PowerChannel& ch = channels[i];
        if (ch.enabled) {
            anyChannelOn = true;
            ch.outputPin->setDriven(true);
            ch.outputPin->setVoltage(ch.voltage);
        } else {
            ch.outputPin->setDriven(false);
            ch.outputPin->setVoltage(0.0f);
        }
    }
    gndPin->setVoltage(0.0f);
    gndPin->setDriven(anyChannelOn);
    gndPin->setConnectedToGnd(anyChannelOn);
}
