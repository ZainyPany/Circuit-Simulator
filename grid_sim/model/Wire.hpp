#pragma once
#include <string>
#include "grid_sim/model/Pin.hpp"

// Wire aggregates two non-owning Pin* pointers (Output -> Input),
// enforces electrical safety guardrails, and stores its palette color index (0..4).
class Wire {
private:
    Pin* sourcePin;
    Pin* destinationPin;
    int colorIndex; // 0..4 cycling across 5 distinct wire colors

public:
    Wire(Pin* source, Pin* destination, int colorIdx = 0);

    // Safety guardrails: validates Output <-> Input and prevents power shorts
    static bool canConnect(const Pin* a, const Pin* b, std::string& reasonOut);

    void propagate();

    Pin* getSource() const;
    Pin* getDestination() const;
    int getColorIndex() const;
    float getVoltage() const;
    bool isHigh() const;
    bool isOvervoltage() const;

    // Operator overloading: checks if two wires connect the exact same (source -> destination) pins
    bool operator==(const Wire& other) const;
    bool operator!=(const Wire& other) const;
};
