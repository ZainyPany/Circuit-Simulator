#pragma once
#include <memory>
#include <string>
#include <vector>
#include "grid_sim/model/Pin.hpp"

struct PowerChannel {
    std::string name;
    float voltage;
    float minVoltage;
    float maxVoltage;
    bool adjustable;
    bool enabled;
    std::unique_ptr<Pin> outputPin;
};

// 4-Channel Bench Power Supply:
//   - CH1, CH2, CH3 : Adjustable 0.0V to 9.0V (0.5V step)
//   - CH4 (5V FIX)  : Fixed 5.0V channel
//   - Shared GND    : 0V reference terminal for DIP ICs
class PowerSupply {
private:
    std::vector<PowerChannel> channels;
    std::unique_ptr<Pin> gndPin;

public:
    static const int CHANNEL_COUNT = 4;
    static const int FIXED_5V_INDEX = 3;

    PowerSupply();

    int getChannelCount() const;
    const PowerChannel& getChannel(int index) const;

    void toggleChannel(int index);
    void setChannelEnabled(int index, bool on);
    void setChannelVoltage(int index, float volts);
    void adjustVoltage(int index, float delta);

    Pin* getChannelPin(int index) const;
    Pin* getGndPin() const;

    float getFixed5VOutput() const;
    void updatePins();
};
