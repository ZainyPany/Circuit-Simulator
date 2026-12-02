#include "grid_sim/model/Wire.hpp"
#include <stdexcept>

// Constructs a Wire after checking safety guardrails, normalizing direction so sourcePin is always Output -> destinationPin is Input.
Wire::Wire(Pin* source, Pin* destination, int colorIdx)
    : sourcePin(source), destinationPin(destination), colorIndex(colorIdx % 5) {
    if (colorIndex < 0) colorIndex = 0;
    std::string reason;
    if (!canConnect(source, destination, reason)) {
        throw std::invalid_argument(reason);
    }
    // Always normalize so sourcePin is Output and destinationPin is Input
    if (sourcePin->getDirection() == Pin::Direction::Input) {
        Pin* tmp = sourcePin;
        sourcePin = destinationPin;
        destinationPin = tmp;
    }
}

// Electrical safety guardrails: rejects Output->Output, Input->Input, self-shorts, and Power/GND mismatches.
// Writes a user-friendly explanation into reasonOut whenever a connection is blocked.
bool Wire::canConnect(const Pin* a, const Pin* b, std::string& reasonOut) {
    if (a == nullptr || b == nullptr) {
        reasonOut = "Blocked: Invalid pin.";
        return false;
    }
    if (a == b) {
        reasonOut = "Blocked: Cannot connect a pin to itself.";
        return false;
    }
    if (a->getDirection() == b->getDirection()) {
        if (a->getDirection() == Pin::Direction::Output) {
            reasonOut = "Blocked: Cannot connect Output to Output (short circuit).";
        } else {
            reasonOut = "Blocked: Cannot connect Input to Input (no driver).";
        }
        return false;
    }

    const Pin* outPin = (a->getDirection() == Pin::Direction::Output) ? a : b;
    const Pin* inPin  = (a->getDirection() == Pin::Direction::Output) ? b : a;

    // Prevent connecting a component's own output back into its own input
    if (outPin->getOwner() != nullptr && outPin->getOwner() == inPin->getOwner()) {
        reasonOut = "Blocked: Cannot short a component to itself.";
        return false;
    }

    // Power role safety rules
    if (outPin->getRole() == Pin::Role::Vcc && inPin->getRole() == Pin::Role::Gnd) {
        reasonOut = "Blocked: Cannot short Power (+V) directly to GND.";
        return false;
    }
    if (outPin->getRole() == Pin::Role::Gnd && inPin->getRole() == Pin::Role::Vcc) {
        reasonOut = "Blocked: Cannot connect GND to a VCC pin.";
        return false;
    }
    if (outPin->getRole() == Pin::Role::Signal && inPin->getRole() != Pin::Role::Signal) {
        reasonOut = "Blocked: Signal outputs cannot power VCC/GND pins.";
        return false;
    }

    reasonOut.clear();
    return true;
}

// Copies the voltage (or GND connectivity) from the Output sourcePin onto the Input destinationPin.
void Wire::propagate() {
    if (sourcePin == nullptr || destinationPin == nullptr) return;

    if (sourcePin->getRole() == Pin::Role::Gnd) {
        destinationPin->setVoltage(0.0f);
        destinationPin->setDriven(sourcePin->isConnectedToGnd());
        destinationPin->setConnectedToGnd(sourcePin->isConnectedToGnd());
    } else {
        destinationPin->setVoltage(sourcePin->getVoltage());
        destinationPin->setDriven(sourcePin->isDriven());
    }
}

// Returns the non-owning Output pin pointer (Aggregation).
Pin* Wire::getSource() const { return sourcePin; }

// Returns the non-owning Input pin pointer (Aggregation).
Pin* Wire::getDestination() const { return destinationPin; }

// Returns this wire's assigned color palette index (0..4).
int Wire::getColorIndex() const { return colorIndex; }

// Returns the voltage currently carried by this wire.
float Wire::getVoltage() const { return sourcePin ? sourcePin->getVoltage() : 0.0f; }

// Returns true if the wire is carrying a TTL HIGH voltage (>= 2.0V).
bool Wire::isHigh() const { return sourcePin ? sourcePin->isHigh() : false; }

// Returns true if the wire is carrying an unsafe overvoltage (> 5.5V).
bool Wire::isOvervoltage() const { return sourcePin ? sourcePin->isOvervoltage() : false; }

// Equality operator overload: two wires are equal if they connect the exact same source and destination pins.
bool Wire::operator==(const Wire& other) const {
    return sourcePin == other.sourcePin && destinationPin == other.destinationPin;
}

// Inequality operator overload: negation of Wire::operator==.
bool Wire::operator!=(const Wire& other) const {
    return !(*this == other);
}
