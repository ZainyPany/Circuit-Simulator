#pragma once
#include <string>
#include "grid_sim/model/Pin.hpp"

// Wire aggregates two non-owning Pin* pointers (Output -> Input)
// and enforces electrical safety guardrails.
class Wire {
private:
    Pin* sourcePin;
    Pin* destinationPin;

public:
    Wire(Pin* source, Pin* destination);

    // Safety guardrails: validates Output <-> Input and prevents power shorts
    static bool canConnect(const Pin* a, const Pin* b, std::string& reasonOut);

    void propagate();

    Pin* getSource() const;
    Pin* getDestination() const;
    float getVoltage() const;
    bool isHigh() const;
    bool isOvervoltage() const;
};
